#!/usr/bin/env python3
"""Include what you use: check that each file includes the headers it uses.

Fails if a file includes a header that it does not use, or uses a name without
directly including a header that declares it; a header included only through
another header does not count.

Usage:
  scripts/check-includes.py -p BUILD_DIR FILE...       (compile_commands.json in BUILD_DIR)
  scripts/check-includes.py FILE... -- COMPILER_ARGS   (no compile database)

Each file (a source or a header) is analysed with clang-include-cleaner, from
LLVM's clang-tools. CLANG_INCLUDE_CLEANER names the tool; by default it is
clang-include-cleaner, or else the newest clang-include-cleaner-N.

- Qt: the tool names Qt's header files (<qwidget.h>). Include the class header
  (<QWidget>) as usual: one whose content is '#include "qwidget.h"' counts as
  including that file. The Qt headers are found from the compile database.
- C library: <cstdio> counts as including stdio.h, and so on, as the tool
  asks for the C header when a name is used without std::.
- Windows: <windows.h> counts as including the Windows SDK headers it is made
  of (minwindef.h, winnt.h, ...), which the tool would otherwise ask for.
- An include that a file needs for a reason the tool cannot see (such as Qt's
  <QtTest>) is kept by ending its line with '// IWYU pragma: keep'.
- IGNORED lists headers that are never included directly: Qt's macro and
  namespace headers, which every Qt class header brings in, and Boost's
  internal and forward-declaration headers, which its public headers bring in.
"""

import glob
import json
import os
import re
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

IGNORED = [
    r'qobjectdefs\.h', r'qnamespace\.h', r'qglobal\.h', r'qwindowdefs\.h',
    r'qtypes\.h', r'qtmetamacros\.h', r'qtestcase\.h', r'qtest\.h',
    r'qstringliteral\.h', r'qhashfunctions\.h', r'qpaintdevice\.h',
    r'boost/.*/detail/.*', r'boost/pending/.*', r'boost/numeric/ublas/fwd\.hpp',
    r'boost/numeric/ublas/matrix_expression\.hpp',
    r'boost/numeric/ublas/vector_expression\.hpp',
    r'boost/numeric/ublas/exception\.hpp',
    r'boost/core/no_exceptions_support\.hpp', r'boost/graph/graph_selectors\.hpp',
]

# Public headers that stand for internal ones: including the key provides
# every header the pattern matches.
UMBRELLAS = {
    'windows.h': re.compile(
        r'(minwindef|minwinbase|windef|winnt|winbase|winuser|wingdi|basetsd|winerror|guiddef|'
        r'handleapi|synchapi|fileapi|ioapiset|errhandlingapi|processthreadsapi|libloaderapi|'
        r'sysinfoapi)\.h', re.IGNORECASE),
}
UMBRELLAS.update({
    'c' + name: re.compile(re.escape(name) + r'\.h')
    for name in ('assert', 'ctype', 'errno', 'fenv', 'float', 'inttypes', 'limits', 'locale',
                 'math', 'setjmp', 'signal', 'stdarg', 'stddef', 'stdint', 'stdio', 'stdlib',
                 'string', 'time', 'uchar', 'wchar', 'wctype')
})

INCLUDE = re.compile(r'^\s*#\s*include\s*<([^>]+)>')
FORWARD = re.compile(r'#include "([A-Za-z0-9_]+\.h)"')


def find_tool():
    tool = os.environ.get('CLANG_INCLUDE_CLEANER')
    if tool:
        return tool
    if shutil.which('clang-include-cleaner'):
        return 'clang-include-cleaner'
    found = set()
    for d in os.environ.get('PATH', '').split(os.pathsep):
        found.update(os.path.basename(p) for p in glob.glob(os.path.join(d, 'clang-include-cleaner-[0-9]*')))
    if found:
        return max(found, key=lambda n: int(re.sub(r'\D', '', n) or 0))
    sys.exit('check-includes: clang-include-cleaner not found (install clang-tools)')


def qt_forwarding_headers(build_dir):
    """Map each Qt class header (QWidget) to the file it includes (qwidget.h)."""
    if not build_dir:
        return {}
    roots = set()
    for entry in json.load(open(os.path.join(build_dir, 'compile_commands.json'))):
        args = entry.get('arguments') or entry.get('command', '').split()
        for i, arg in enumerate(args):
            path = arg[2:] if arg.startswith('-I') and len(arg) > 2 else None
            if arg in ('-I', '-isystem') and i + 1 < len(args):
                path = args[i + 1]
            if path and os.path.basename(os.path.normpath(path)).startswith('Qt'):
                roots.add(os.path.normpath(path))
    forward = {}
    for root in roots:
        for path in glob.glob(os.path.join(root, 'Q*')):
            if os.path.isfile(path) and '.' not in os.path.basename(path):
                with open(path, errors='ignore') as f:
                    m = FORWARD.fullmatch(f.read().strip())
                if m:
                    forward[os.path.basename(path)] = m.group(1)
    return forward


def check(tool, file, db_args, compiler_args, forward):
    cmd = [tool, *db_args, '--print=changes', '--ignore-headers=' + ','.join(IGNORED), file, *compiler_args]
    res = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True)
    if res.returncode != 0:
        return ['%s: clang-include-cleaner could not analyse this file' % file]
    with open(file, errors='ignore') as f:
        included = {m.group(1) for m in map(INCLUDE.match, f) if m}
    via_qt = {forward[h] for h in included if h in forward}
    unused, missing = [], []
    for line in res.stdout.splitlines():
        if line.startswith('- '):
            unused.append(line[2:])
        elif line.startswith('+ '):
            header = line[2:].strip()
            if header.strip('<>"') not in via_qt:
                missing.append(header)
    for umbrella, members in UMBRELLAS.items():
        wanted = [h for h in missing if members.fullmatch(h.strip('<>"'))]
        if not wanted:
            continue
        missing = [h for h in missing if h not in wanted]
        if umbrella in included:
            unused = [u for u in unused if not u.startswith('<%s>' % umbrella)]
        else:
            missing.append('<%s>' % umbrella)
    return (['%s: unused include %s' % (file, u) for u in unused]
            + ['%s: missing include %s' % (file, m) for m in missing])


def main(argv):
    db_args, files, compiler_args, build_dir = [], [], [], None
    i = 0
    while i < len(argv):
        if argv[i] == '-p' and i + 1 < len(argv):
            build_dir = argv[i + 1]
            db_args = ['-p', build_dir]
            i += 2
        elif argv[i] == '--':
            compiler_args = argv[i:]
            break
        else:
            files.append(argv[i])
            i += 1
    if not files:
        sys.exit(__doc__)
    tool = find_tool()
    forward = qt_forwarding_headers(build_dir)
    with ThreadPoolExecutor(max_workers=os.cpu_count()) as pool:
        results = pool.map(lambda f: check(tool, f, db_args, compiler_args, forward), files)
    findings = [line for result in results for line in result]
    for line in findings:
        print(line)
    return 1 if findings else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
