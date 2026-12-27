#!/usr/bin/env python3
"""Find what could be constexpr (or constinit) but is not.

Usage:
  scripts/check-constexpr.py -p BUILD_DIR [options] FILE...
  scripts/check-constexpr.py [options] FILE... -- COMPILER_ARGS

  --fix   write the missing specifiers into the files. A function defined in a
          source file but declared in a header is only reported: to be
          constexpr it has to move to the header, where its users see it

No released tool does this for GCC or Clang, so this one asks the compiler. It
marks every candidate in a file constexpr, compiles the result in memory with
libclang, takes the mark off whatever has an error, and repeats until the rest
compiles. What is left could have been constexpr all along: it is printed,
and the script fails. Candidates are:
- const variables, local ones included, with an initialiser (constexpr);
- other variables with static storage: a constant initialiser makes them
  constinit;
- functions, constructors and member functions.

Only classes that can have constexpr objects count: literal types with a
trivial destructor. Not reported are therefore variables of, member functions
of, and functions that take or return any other class. std::string and
std::vector are such classes: since C++20 they work inside a compile-time
calculation, but an object cannot outlive it, and support varies between
standard libraries. Also left out: virtual functions, main(), destructors, and
anything in a template or a macro, whose errors only show once it is
instantiated.

What has to stay as it is, for example because only Clang accepts it as
constexpr, gets a '// not-constexpr: <why>' comment on its line or above it.

Needs Python's clang.cindex and libclang (Ubuntu: python3-clang).
"""

import argparse
import json
import os
import re
import shlex
import sys
from bisect import bisect_right
from concurrent.futures import ProcessPoolExecutor

try:
    from clang import cindex
    from clang.cindex import CursorKind as K, StorageClass, TypeKind
except ImportError:
    sys.exit('check-constexpr: needs Python\'s clang.cindex (Ubuntu: python3-clang)')

REPO = os.path.dirname(os.path.dirname(os.path.realpath(__file__)))
FUNCTIONS = {K.FUNCTION_DECL, K.CXX_METHOD, K.CONSTRUCTOR, K.CONVERSION_FUNCTION}
TEMPLATES = {K.FUNCTION_TEMPLATE, K.CLASS_TEMPLATE, K.CLASS_TEMPLATE_PARTIAL_SPECIALIZATION}
CLASSES = {K.CLASS_DECL, K.STRUCT_DECL, K.UNION_DECL}
# Where the C math functions are declared. None is constexpr before C++23,
# though some compilers and libraries evaluate some of them anyway
MATH_HEADERS = {'cmath', 'math.h', 'mathcalls.h', 'std_abs.h', 'stdlib.h', 'cstdlib'}
# Specifiers that by convention come before constexpr
LEADING = {'static', 'inline', 'explicit', 'friend', 'thread_local'}
SUPPRESS = re.compile(rb'//.*\bnot-constexpr:\s*\S')
# Compile the #includes at the top of a file once, on the first parse, so that
# every later parse of the edited file is quick (libclang's
# PrecompiledPreamble | CreatePreambleOnFirstParse)
PREAMBLE = 0x04 | 0x100
# Lets the test for literal types name private classes
NO_ACCESS = ['-fno-access-control']

# Text of the files that called functions are declared in
SPECIFIERS = {}


class Candidate:
    def __init__(self, cursor, word, places, owner=None, uses=()):
        self.name = cursor.spelling
        self.is_function = cursor.kind in FUNCTIONS
        self.word = word
        self.places = places      # (file, insert offset, end offset, line, name offset)
        self.owner = owner        # class whose member function this is
        self.uses = set(uses)     # classes that its parameters refer to
        self.key = places[0][:2]
        self.usr = cursor.get_usr()
        # The functions it calls that are not constexpr (yet)
        self.calls = {call.referenced.get_usr() for call in cursor.walk_preorder()
                      if call.kind == K.CALL_EXPR and call.referenced
                      and not callee_is_constexpr(call.referenced)}


class File:
    """One file under analysis, with the edits tried so far."""

    def __init__(self, path, args, options):
        self.path = path
        self.args = args
        self.options = options
        self.texts = {}
        self.tu = None

    def text(self, path):
        if path not in self.texts:
            with open(path, 'rb') as f:
                self.texts[path] = f.read()
        return self.texts[path]

    def parse(self, marked=(), probes=()):
        """Compiles the file with these candidates marked; returns its errors
        as (file, offset in the file on disk, message)."""
        inserts = {}
        for cand in marked:
            for place in cand.places:
                inserts.setdefault(place[0], {})[place[1]] = cand.word.encode() + b' '
        unsaved, maps = [], {}
        for path in set(inserts) | {self.path}:
            src, out, pos, starts, shifts = self.text(path), [], 0, [], [0]
            for off in sorted(inserts.get(path, {})):
                word = inserts[path][off]
                out += [src[pos:off], word]
                pos = off
                starts.append(off + shifts[-1] + len(word))
                shifts.append(shifts[-1] + len(word))
            out.append(src[pos:])
            if path == self.path:
                out += [b'\n#line 1 "probes"\n'] + [
                    b'static_assert(__is_literal_type(%s) && __is_trivially_destructible(%s), '
                    b'"probe %d");\n' % (p.encode(), p.encode(), i)
                    for i, p in enumerate(probes)]
            # latin-1 keeps one byte one character, so offsets stay right
            unsaved.append((path, b''.join(out)))
            maps[path] = (starts, shifts)
        unsaved = [(p, t.decode('utf-8', 'surrogateescape')) for p, t in unsaved]
        if self.tu is None:
            self.tu = cindex.Index.create().parse(self.path, self.args, unsaved, self.options)
        else:
            self.tu.reparse(unsaved, self.options)
        errors = []
        for diag in self.tu.diagnostics:
            if diag.severity < cindex.Diagnostic.Error:
                continue
            where = []
            for d in [diag] + list(diag.children):
                if not d.location.file:
                    continue
                path, off = os.path.realpath(d.location.file.name), d.location.offset
                if path in maps:
                    starts, shifts = maps[path]
                    off -= shifts[bisect_right(starts, off)]
                where.append((path, off))
            errors.append((where, diag.spelling))
        return errors

    def candidates(self):
        found, seen = [], set()
        lines = self.text(self.path).split(b'\n')

        def visit(cursor, parents):
            for c in cursor.get_children():
                if cursor.kind == K.TRANSLATION_UNIT and (
                        not c.location.file or os.path.realpath(c.location.file.name) != self.path):
                    continue
                if c.kind in TEMPLATES:
                    continue
                cand = self.candidate(c, parents)
                if cand and cand.key not in seen:
                    here, above = cand.places[0][3] - 1, cand.places[0][3] - 2
                    while above > 0 and lines[above].lstrip().startswith(b'//') and \
                            not SUPPRESS.search(lines[above]):
                        above -= 1
                    if not SUPPRESS.search(lines[here]) and not (
                            above >= 0 and lines[above].lstrip().startswith(b'//') and
                            SUPPRESS.search(lines[above])):
                        seen.add(cand.key)
                        found.append(cand)
                visit(c, parents + [c])
        visit(self.tu.cursor, [])
        return found

    def candidate(self, c, parents):
        parent = parents[-1].kind if parents else None
        name = c.spelling.encode()
        if not name or self.text(self.path)[c.location.offset:][:len(name)] != name:
            return None  # unnamed, or from a macro
        if c.kind == K.VAR_DECL:
            if parent == K.CXX_FOR_RANGE_STMT or not c.is_definition():
                return None
            place = self.place(c)
            if not place:
                return None
            typ = c.type
            while typ.kind in (TypeKind.CONSTANTARRAY, TypeKind.INCOMPLETEARRAY):
                typ = typ.get_array_element_type()
            typ = typ.get_canonical()
            if typ.is_const_qualified():
                return Candidate(c, 'constexpr', [place], uses=filter(None, [class_of(typ)]))
            in_function = any(p.kind in FUNCTIONS or p.kind == K.LAMBDA_EXPR for p in parents)
            if typ.kind not in (TypeKind.LVALUEREFERENCE, TypeKind.RVALUEREFERENCE) and (
                    not in_function or c.storage_class == StorageClass.STATIC):
                return Candidate(c, 'constinit', [place])
            return None
        if c.kind not in FUNCTIONS or not c.is_definition() or c.spelling == 'main':
            return None
        if c.is_virtual_method() or c.is_default_method() or c.is_deleted_method():
            return None
        if any(p.kind in FUNCTIONS or p.kind == K.LAMBDA_EXPR for p in parents):
            return None  # member of a local class
        places = [self.place(c)]
        first = c.canonical
        if first.location.file and first != c:
            path = os.path.realpath(first.location.file.name)
            if path != self.path and not path.startswith(REPO + os.sep):
                return None
            places.append(self.place(first, path))
        if None in places:
            return None
        owner = None
        if c.kind != K.FUNCTION_DECL:
            owner = qualified(c.semantic_parent)
        uses = [t for t in map(class_of, c.type.argument_types()) if t]
        uses += [t for t in [class_of(c.result_type)] if t]
        return Candidate(c, 'constexpr', places, owner, uses)

    def place(self, c, path=None):
        """Where the specifier goes: after attributes and static, inline, ..."""
        path = path or self.path
        depth, start = 0, None
        for tok in c.get_tokens():
            if tok.extent.start.offset >= c.location.offset:
                break
            if tok.spelling in ('constexpr', 'consteval', 'constinit'):
                return None
            if start is None:
                if tok.spelling == '[':
                    depth += 1
                elif tok.spelling == ']':
                    depth -= 1
                elif depth == 0 and tok.spelling not in LEADING:
                    start = tok.extent.start.offset
        if start is None:
            start = c.location.offset
        return (path, start, c.extent.end.offset, c.location.line, c.location.offset)


def callee_is_constexpr(callee):
    if callee.kind not in FUNCTIONS and callee.kind != K.FUNCTION_TEMPLATE:
        return True  # such as a call through a lambda or function pointer
    if callee.is_default_method() or not callee.location.file:
        return True  # defaulted, implicit or built in
    if os.path.basename(callee.location.file.name) in MATH_HEADERS:
        return False
    for decl in filter(None, [callee, callee.canonical, callee.get_definition()]):
        if not decl.location.file or decl.extent.start.offset >= decl.location.offset \
                and decl.kind != K.CONSTRUCTOR:
            return True
        path = decl.location.file.name
        if path not in SPECIFIERS:
            with open(path, 'rb') as f:
                SPECIFIERS[path] = f.read()
        # The specifier may come from a macro, such as Q_DECL_CONSTEXPR
        text = SPECIFIERS[path][decl.extent.start.offset:decl.location.offset]
        if re.search(rb'constexpr|consteval', text, re.IGNORECASE):
            return True
    # The class name of an implicit constructor is not a constructor
    return callee.kind == K.CONSTRUCTOR and callee.location == callee.semantic_parent.location


def qualified(cursor):
    names = []
    while cursor and cursor.kind != K.TRANSLATION_UNIT:
        if cursor.spelling and not cursor.is_anonymous():
            names.insert(0, cursor.spelling)
        cursor = cursor.semantic_parent
    return '::' + '::'.join(names)


def class_of(typ):
    """The class that a parameter is or refers to; '' for other types."""
    typ = typ.get_canonical()
    while typ.kind in (TypeKind.LVALUEREFERENCE, TypeKind.RVALUEREFERENCE, TypeKind.POINTER):
        typ = typ.get_pointee()
    return typ.spelling.replace('const ', '').replace('(anonymous namespace)::', '') \
        if typ.kind == TypeKind.RECORD else ''


def settle(file, kept, tried):
    """Drops from 'tried' what does not compile while 'kept' is marked too."""
    tried = list(tried)
    while tried:
        errors = file.parse(kept + tried)
        if not errors:
            break
        bad = set()
        for where, _ in errors:
            # The error itself, or else one of its notes
            for path, off in where:
                hits = [(p[2] - p[1], i) for i, cand in enumerate(tried) for p in cand.places
                        if p[0] == path and p[1] <= off < p[2] + 1]
                if hits:
                    bad.add(min(hits)[1])
                    break
        if not bad:
            if len(tried) == 1:
                return []
            half = len(tried) // 2
            first = settle(file, kept, tried[:half])
            return first + settle(file, kept + first, tried[half:])
        tried = [cand for i, cand in enumerate(tried) if i not in bad]
    return tried


def admit(file, kept, cands):
    """The candidates that can be marked together with those already kept."""
    while True:
        cands = settle(file, kept, callable_(kept, cands))
        good = usable(file, kept, cands)
        if len(good) == len(cands):
            return cands
        cands = good


def callable_(kept, cands):
    """The candidates that only call what is, or can be, constexpr."""
    while True:
        known = {c.usr for c in kept + cands}
        left = [c for c in cands if c.calls <= known]
        if len(left) == len(cands):
            return left
        cands = left


def usable(file, kept, cands):
    """The candidates that only involve classes that have compile-time objects
    once all of these are marked."""
    needs = set().union(*[c.uses | {c.owner} for c in cands]) - {None}
    good = (literal(file, kept + cands, needs) if needs else set()) | {None}
    return [c for c in cands if c.uses <= good and c.owner in good]


def literal(file, kept, classes):
    """Which of these classes can have objects at compile time."""
    classes = sorted(classes)
    failed, unknown = set(), []
    for _, message in file.parse(kept, classes):
        m = re.search(r'probe (\d+)', message)
        if m:
            failed.add(int(m[1]))
        else:
            unknown.append(message)
    if unknown:  # a class that cannot be named here: try them one by one
        if len(classes) == 1:
            return set()
        half = len(classes) // 2
        return literal(file, kept, classes[:half]) | literal(file, kept, classes[half:])
    return {c for i, c in enumerate(classes) if i not in failed}


def analyse(job):
    path, args = job
    # The first settings are the quickest and most thorough; uBLAS headers do
    # not compile from a preamble, and some code tests whether it has access
    for extra, options in ((NO_ACCESS, PREAMBLE), (NO_ACCESS, 0), ([], 0)):
        file = File(path, args + extra, options)
        errors = file.parse()
        if not errors:
            break
    if errors:
        return path, None, errors[0][1]
    cands = file.candidates()
    kept = []
    # Each kind can make another possible, so go round until nothing is added
    while True:
        before = len(kept)
        left = [c for c in cands if c not in kept]
        kept += admit(file, kept, [c for c in left if not c.is_function])
        kept += admit(file, kept, [c for c in left if c.is_function])
        if len(kept) == before:
            break
    found = [(c.places, c.word, c.name, c.is_function) for c in kept]
    return path, sorted(found), None


def compile_args(build_dir, files):
    """Compiler arguments of each file; a header gets those of a source file."""
    with open(os.path.join(build_dir, 'compile_commands.json'), encoding='utf-8') as f:
        commands = {os.path.realpath(e['file']): e for e in json.load(f)}
    out = {}
    for path in files:
        entry = commands.get(path)
        if not entry:
            near = [p for p in commands if os.path.dirname(p) == os.path.dirname(path)]
            entry = commands[sorted(near or commands)[0]]
        args = shlex.split(entry['command'])[1:]
        source = args.index('-c')
        del args[source:source + 2]
        if '-o' in args:
            del args[args.index('-o'):args.index('-o') + 2]
        out[path] = args
    return out


def resource_args():
    """Points libclang to the compiler's own headers (such as stddef.h), which
    it does not find itself when installed as Debian and Ubuntu do."""
    version = cindex.conf.lib.clang_getClangVersion
    version.restype = cindex._CXString  # pylint: disable=protected-access
    text = version()
    text = text if isinstance(text, str) else cindex.conf.lib.clang_getCString(text)
    major = re.search(r'version (\d+)', text)[1]
    path = f'/usr/lib/llvm-{major}/lib/clang/{major}'
    return ['-resource-dir', path] if os.path.isdir(path) else []


def in_header(places):
    """Whether it is defined in this file but declared in a header."""
    return len({place[0] for place in places}) > 1


def write(found):
    edits = {}
    for places, word, _, is_function in found:
        for path, off, _, _, name_off in places:
            edits.setdefault(path, {})[off] = (word, name_off, is_function)
    for path, by_offset in edits.items():
        with open(path, 'rb') as f:
            text = f.read()
        for off in sorted(by_offset, reverse=True):
            word, name_off, is_function = by_offset[off]
            spec = text[off:name_off]
            if word == 'constexpr' and not is_function:
                # constexpr implies const: drop the const of the variable itself
                spec, n = re.subn(rb'\s*\bconst(\s*)$', rb'\1', spec)
                if not n and b'*' not in spec:
                    spec = re.sub(rb'^const\s+', b'', spec)
            text = text[:off] + word.encode() + b' ' + spec + text[name_off:]
        with open(path, 'wb') as f:
            f.write(text)


def main():
    argv, extra = sys.argv[1:], []
    if '--' in argv:
        argv, extra = argv[:argv.index('--')], argv[argv.index('--') + 1:]
    parser = argparse.ArgumentParser(description=__doc__.split('\n', maxsplit=1)[0])
    parser.add_argument('-p', dest='build_dir')
    parser.add_argument('--fix', action='store_true')
    parser.add_argument('-j', type=int, default=os.cpu_count())
    parser.add_argument('files', nargs='+')
    opts = parser.parse_args(argv)
    files = [os.path.realpath(f) for f in opts.files]
    args = compile_args(opts.build_dir, files) if opts.build_dir else {f: extra for f in files}
    common = ['-xc++', '-ferror-limit=0', '-Wno-everything', '-Werror=invalid-constexpr',
              # Things only a later standard allows in a constexpr function
              *(f'-Werror=c++{year}-extensions' for year in ('14', '17', '20', '2b'))]
    common += resource_args()
    failed, found = False, []
    with ProcessPoolExecutor(opts.j) as pool:
        jobs = [(f, common + args[f]) for f in files]
        for path, result, error in pool.map(analyse, jobs):
            rel = os.path.relpath(path)
            if error:
                failed = True
                print(f'{rel}: could not analyse: {error}')
                continue
            for places, word, name, is_function in result:
                kind = 'function' if is_function else 'variable'
                away = ' (if moved to the header)' if in_header(places) else ''
                print(f'{rel}:{places[0][3]}: {kind} \'{name}\' can be {word}{away}')
            found += result
    if opts.fix:
        write([f for f in found if not in_header(f[0])])
        found = [f for f in found if in_header(f[0])]
    print(f'check-constexpr: {len(files)} files, {len(found)} missing constexpr or constinit')
    return 1 if failed or found else 0


if __name__ == '__main__':
    sys.exit(main())
