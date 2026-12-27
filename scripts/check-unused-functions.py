#!/usr/bin/env python3
"""Fail on functions in app/ that nothing calls.

Usage: scripts/check-unused-functions.py

Runs cppcheck's unusedFunction check over app/ (the application and its
tests, so a function only the tests call counts as used), then drops what
cppcheck cannot see being called:
- virtual functions and overrides, called through a base class;
- the tests' private slots, which QTest calls.
It prints the functions left and fails if there are any. A function that is
unused on purpose is kept with a '// cppcheck-suppress unusedFunction'
comment on the line above it.

Signals and slots are connected with member-function pointers
(&Class::name), which cppcheck sees as uses. The string-based SIGNAL() and
SLOT() macros hide the call from it, so this also fails on any use of them.

cppcheck checks unused functions only over the whole program at once, so
this runs on one core and takes about a minute.
"""

import os
import re
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
APP = os.path.join(REPO, 'app')


def sources():
    """Every C++ source and header of app/, as {path: text}."""
    out = {}
    for root, dirs, files in os.walk(APP):
        dirs[:] = [d for d in dirs if d not in ('resources', 'cmake')]
        for name in files:
            if name.endswith(('.cpp', '.h')):
                path = os.path.join(root, name)
                with open(path, encoding='utf-8', errors='replace') as f:
                    out[os.path.relpath(path, REPO).replace(os.sep, '/')] = f.read()
    return out


def string_connects(texts):
    """Lines of code (not comments) that use SIGNAL() or SLOT()."""
    out = []
    for path, text in texts.items():
        for number, line in enumerate(text.splitlines(), 1):
            code = line.split('//', 1)[0]
            if re.search(r'\b(?:SIGNAL|SLOT)\s*\(', code):
                out.append('%s:%d' % (path, number))
    return out


def virtual_names(texts):
    """Names of virtual functions and overrides, called through a base class."""
    names = set()
    for text in texts.values():
        names.update(re.findall(r'\b(\w+)\s*\([^;{)]*\)[^;{]*\boverride\b', text))
        names.update(re.findall(r'\bvirtual\b[^;{(]*?\b(\w+)\s*\(', text))
    return names


def test_slots(texts):
    """{test file: names declared in its 'private slots:' section}."""
    out = {}
    for path, text in texts.items():
        if not re.match(r'app/tests/tst_\w+\.cpp$', path):
            continue
        m = re.search(r'private slots:(.*?)\n\s*(?:public|protected|private)?\s*\w*:?\s*};',
                      text, re.DOTALL)
        if m:
            out[path] = set(re.findall(r'void (\w+)\(\);', m.group(1)))
    return out


def main():
    texts = sources()
    strings = string_connects(texts)
    for where in strings:
        print('%s: connect with &Class::name, not SIGNAL() or SLOT()' % where)
    if strings:
        sys.exit('check-unused-functions: %d string-based connect(s)' % len(strings))
    includes = sorted({'-I' + os.path.dirname(p) for p in texts})
    cmd = ['cppcheck', '--enable=unusedFunction', '--std=c++20', '--library=qt',
           '--inline-suppr', '--quiet', '--suppress=missingIncludeSystem',
           '--template={file}:{line}: {id}: {message}', *includes, 'app']
    result = subprocess.run(cmd, cwd=REPO, capture_output=True, text=True)
    findings = []
    for line in result.stderr.splitlines():
        m = re.match(r"(.+?):(\d+): unusedFunction: The function '(\w+)' is never used", line)
        if m:
            findings.append((m.group(1).replace(os.sep, '/'), int(m.group(2)), m.group(3)))
        elif line.strip():
            print(line, file=sys.stderr)
    if result.returncode != 0:
        sys.exit('check-unused-functions: cppcheck failed (exit code %d)' % result.returncode)

    virtual = virtual_names(texts)
    slots = test_slots(texts)
    left = [(f, n, name) for f, n, name in findings
            if name not in virtual and name not in slots.get(f, set())]
    for f, n, name in sorted(left):
        print("%s:%d: '%s' is never called" % (f, n, name))
    print('check-unused-functions: %d reported by cppcheck, %d virtual or test '
          'slots, %d unused' % (len(findings), len(findings) - len(left), len(left)))
    sys.exit(1 if left else 0)


if __name__ == '__main__':
    main()
