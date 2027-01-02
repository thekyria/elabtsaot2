#!/usr/bin/env python3
"""Make the Windows package's SBOM readable by a vulnerability scanner.

  python3 scripts/sbom-cpes.py sbom.cdx.json > scan.cdx.json

The SBOM (scripts/package-sbom.py) names MSYS2 packages as pkg:alpm/msys2/...,
which no vulnerability database covers, so a scanner reports nothing for them,
however old they are. This writes a copy for scanning only, in which each of
them has instead the CPE names that the National Vulnerability Database uses.

It fails on an MSYS2 package with no entry in CPES below, so that a new
dependency is not silently left unscanned.
"""

import json
import sys

# MSYS2 package (without its prefix) -> the vendor:product names of its CPEs.
# Check a new one against the database: a wrong name also finds nothing.
CPES = {
    'blas': ['lapack_project:lapack'],  # the reference BLAS is part of LAPACK
    'boost': ['boost:boost'],
    'brotli': ['google:brotli'],
    'bzip2': ['bzip:bzip2', 'bzip2_project:bzip2'],
    'double-conversion': ['google:double-conversion'],
    'freetype': ['freetype:freetype'],
    'gettext-runtime': ['gnu:gettext'],
    'glib2': ['gnome:glib'],
    'graphite2': ['sil:graphite2'],
    'harfbuzz': ['harfbuzz_project:harfbuzz'],
    'icu': ['icu-project:international_components_for_unicode',
            'unicode:international_components_for_unicode'],
    'lapack': ['lapack_project:lapack'],
    'libb2': ['blake2:libb2'],
    'libc++-runtime': ['llvm:llvm'],
    'libiconv': ['gnu:libiconv'],
    'libjpeg-turbo': ['libjpeg-turbo:libjpeg-turbo'],
    'libpng': ['libpng:libpng'],
    'libxml2': ['xmlsoft:libxml2'],
    'md4c': ['md4c_project:md4c'],
    'pcre2': ['pcre:pcre2'],
    'qt6-base': ['qt:qt'],
    'qt6-svg': ['qt:qt'],
    'qwt-qt6': ['qwt_project:qwt'],
    'zlib': ['zlib:zlib'],
    'zstd': ['facebook:zstandard'],
}


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    with open(sys.argv[1], encoding='utf-8') as f:
        sbom = json.load(f)

    components, unknown, unscanned = [], [], []
    for comp in sbom['components']:
        purl = comp.get('purl', '')
        if not purl.startswith('pkg:alpm/'):
            components.append(comp)
            if not purl:
                unscanned.append(comp['name'])
            continue
        if comp['name'] not in CPES:
            unknown.append(comp['name'])
            continue
        for i, name in enumerate(CPES[comp['name']]):
            copy = dict(comp, cpe='cpe:2.3:a:%s:%s:*:*:*:*:*:*:*' % (name, comp['version']))
            del copy['purl']
            copy['bom-ref'] = '%s#%d' % (comp['bom-ref'], i)
            components.append(copy)
    if unknown:
        sys.exit('sbom-cpes: add to CPES: ' + ', '.join(unknown))

    # The dependency graph names the old bom-refs, and the scanner needs none
    sbom.pop('dependencies', None)
    sbom['components'] = components
    json.dump(sbom, sys.stdout, indent=2)
    if unscanned:
        print('sbom-cpes: no identifier, so not scanned: ' + ', '.join(unscanned), file=sys.stderr)


if __name__ == '__main__':
    main()
