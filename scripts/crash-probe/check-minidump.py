#!/usr/bin/env python3
"""Check that a crash dump can be read with the symbols of its program.

  python3 scripts/crash-probe/check-minidump.py DATABASE_FOLDER EXE
    --expect FUNCTION@FILE... [--absent TEXT...]

DATABASE_FOLDER is the Sentry SDK's; it must hold exactly one crash dump
(*.dmp). The script finds where in EXE the crashed thread was, asks
llvm-symbolizer (which reads the PDB that the executable names) for the
functions and lines, and prints those in the files of --expect. It fails
unless every expected function is among them, with a line in its file, and
if the crash dump contains a text of --absent, such as a secret.

This is a check of the toolchain, not a real stack walk: it looks at every
address on the stack that points into the executable, so it can print
functions that had already returned. Sentry does the real one.
"""

import argparse
import json
import pathlib
import struct
import subprocess
import sys

# Of the minidump format (minidumpapiset.h) and the x64 CONTEXT (winnt.h)
THREAD_LIST, MODULE_LIST, EXCEPTION = 3, 4, 6
CONTEXT_RSP, CONTEXT_RIP = 0x98, 0xF8


class Minidump:
    def __init__(self, data):
        self.data = data
        signature, _, count, directory = self.unpack('<4sIII', 0)
        if signature != b'MDMP':
            sys.exit('check-minidump: not a minidump')
        self.streams = {}
        for i in range(count):
            kind, _, rva = self.unpack('<III', directory + 12 * i)
            self.streams[kind] = rva

    def unpack(self, fmt, offset):
        return struct.unpack_from(fmt, self.data, offset)

    def module(self, name):
        """Base address and size of a loaded module."""
        rva = self.streams[MODULE_LIST]
        for i in range(self.unpack('<I', rva)[0]):
            base, size, _, _, name_rva = self.unpack('<QIIII', rva + 4 + 108 * i)
            length = self.unpack('<I', name_rva)[0]
            path = self.data[name_rva + 4:name_rva + 4 + length].decode('utf-16-le')
            if path.replace('\\', '/').rsplit('/', 1)[-1].lower() == name.lower():
                return base, size
        sys.exit('check-minidump: %s is not in the crash dump' % name)

    def crash(self):
        """Exception code, and the crashed thread's id, RIP and RSP."""
        rva = self.streams[EXCEPTION]
        thread = self.unpack('<I', rva)[0]
        code = self.unpack('<I', rva + 8)[0]
        context = self.unpack('<II', rva + 160)[1]
        return (code, thread, self.unpack('<Q', context + CONTEXT_RIP)[0],
                self.unpack('<Q', context + CONTEXT_RSP)[0])

    def stack(self, thread, rsp):
        """The 8-byte values on a thread's stack, from RSP on."""
        rva = self.streams[THREAD_LIST]
        for i in range(self.unpack('<I', rva)[0]):
            entry = rva + 4 + 48 * i
            if self.unpack('<I', entry)[0] == thread:
                start, size, memory = self.unpack('<QII', entry + 24)
                skip = max(0, rsp - start)
                count = max(0, size - skip) // 8
                return self.unpack('<%dQ' % count, memory + skip)
        sys.exit('check-minidump: the crashed thread is not in the crash dump')


def symbolize(exe, addresses):
    """(function, file, line) of each address relative to the module."""
    out = subprocess.run(
        ['llvm-symbolizer', '--obj=%s' % exe, '--relative-address', '--no-inlines',
         '--output-style=JSON', *('0x%x' % a for a in addresses)],
        check=True, capture_output=True, text=True).stdout
    symbols = [symbol for entry in json.loads(out) for symbol in entry.get('Symbol', [])]
    return [(s['FunctionName'], s['FileName'], s['Line']) for s in symbols]


def main():
    parser = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    parser.add_argument('database', type=pathlib.Path)
    parser.add_argument('exe', type=pathlib.Path)
    parser.add_argument('--expect', action='append', required=True, metavar='FUNCTION@FILE',
                        help='a function the crashed thread was in (repeatable)')
    parser.add_argument('--absent', action='append', default=[], metavar='TEXT',
                        help='a text that must not be in the crash dump (repeatable)')
    args = parser.parse_args()
    expected = [tuple(e.split('@')) for e in args.expect]

    dumps = sorted(args.database.rglob('*.dmp'))
    if len(dumps) != 1:
        sys.exit('check-minidump: %d crash dumps in %s, expected 1' % (len(dumps), args.database))
    dump = Minidump(dumps[0].read_bytes())
    for text in args.absent:
        if text.encode() in dump.data or text.encode('utf-16-le') in dump.data:
            sys.exit('check-minidump: the crash dump contains "%s"' % text)
    base, size = dump.module(args.exe.name)
    code, thread, rip, rsp = dump.crash()
    print('%s: exception 0x%08X' % (dumps[0].name, code))

    # A return address is the instruction after the call: one byte back is in it
    inside = [rip] if base <= rip < base + size else []
    inside += [v - 1 for v in dump.stack(thread, rsp) if base < v < base + size]
    if not inside:
        sys.exit('check-minidump: the crashed thread was not in %s' % args.exe.name)

    found = set()
    for function, path, line in symbolize(args.exe, [a - base for a in inside]):
        file = path.replace('\\', '/').rsplit('/', 1)[-1]
        if line == 0 or file not in [f for _, f in expected]:
            continue  # another file, a library, or not code
        print('  %s at %s:%d' % (function, file, line))
        found.update(e for e in expected if e[0] in function and e[1] == file)
    missing = ['@'.join(e) for e in expected if e not in found]
    if missing:
        sys.exit('check-minidump: not found with a line number: ' + ', '.join(missing))


if __name__ == '__main__':
    main()
