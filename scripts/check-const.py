#!/usr/bin/env python3
"""Const correctness: run cppcheck and fail on its const findings only.

clang-tidy (see .clang-tidy) finds local variables and member functions that
can be const. This finds what it misses: references, pointers and parameters
that can refer to const ("Event& event" -> "Event const& event").

Usage: scripts/check-const.py CPPCHECK_ARGS...

The arguments go to cppcheck as they are: include paths, the standard and the
files or folders to check. cppcheck reports these findings among its style
checks, which are not used otherwise and cannot be enabled one by one, so the
rest are left out here. If cppcheck is wrong, put this on the line above the
finding, and say why:

  // cppcheck-suppress constParameterReference
"""

import re
import subprocess
import sys

CONST_IDS = re.compile(r'const(Parameter|Variable)\w*|functionConst')
MARK = '@finding@'


def main():
    if len(sys.argv) < 2 or sys.argv[1] in ('-h', '--help'):
        print(__doc__)
        return 2
    command = ['cppcheck', '--enable=style', '--inline-suppr', '--quiet',
               '--suppress=missingIncludeSystem',
               '--template=' + MARK + '{id}@{file}:{line}:{column}: {message} [{id}]',
               '--template-location=', *sys.argv[1:]]
    result = subprocess.run(command, stderr=subprocess.PIPE, text=True, check=False)
    findings = set()
    for line in result.stderr.splitlines():
        if not line.startswith(MARK):
            continue
        check_id, _, text = line[len(MARK):].partition('@')
        if CONST_IDS.fullmatch(check_id):
            findings.add(text)
    for text in sorted(findings):
        print(text)
    if result.returncode != 0:
        # Without --error-exitcode, findings do not change the exit code, so
        # this is cppcheck itself failing (bad arguments, a crash)
        print(result.stderr, file=sys.stderr)
        print(f'cppcheck failed with exit code {result.returncode}', file=sys.stderr)
        return 2
    if findings:
        print(f'{len(findings)} const finding(s)')
        return 1
    print('No const findings')
    return 0


if __name__ == '__main__':
    sys.exit(main())
