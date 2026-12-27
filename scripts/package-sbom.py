#!/usr/bin/env python3
"""Write the SBOM and the third-party notices of the Windows package.

Run in the MSYS2 shell that built the package, with MSYS2's own Python
(/usr/bin/python3), which reads MSYS2 paths such as /ucrt64/bin:

  python3 scripts/package-sbom.py dist/elab-tsaot2 --compiled-in boost

It asks pacman which MSYS2 package installed each file of the package, and
writes into the package folder:

- sbom.cdx.json: a CycloneDX 1.5 SBOM of the application and every
  third-party component in it: the MSYS2 packages whose files it ships or
  that are compiled into it (--compiled-in, such as Boost, which is
  header-only), and the components listed in OTHER_COMPONENTS below.
- THIRD-PARTY-NOTICES.txt: each component's version, home page and license,
  then the license texts that MSYS2 installs with each package.

It fails if a file of the package is neither the application's own (OWN
below) nor installed by an MSYS2 package, so that the SBOM always covers the
whole package.
"""

import argparse
import datetime
import hashlib
import json
import os
import re
import subprocess
import sys
import uuid

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REPO_URL = 'https://github.com/thekyria/elabtsaot2'

# The application's own files in the package, relative to it: built from this
# repository or written by this script
OWN = re.compile(r'(elab-tsaot2\.exe|CyUSB\.dll|LICENSE|README\.md|examples/.*|'
                 r'sbom\.cdx\.json|THIRD-PARTY-NOTICES\.txt)', re.IGNORECASE)

# Third-party code in the package that does not come from MSYS2
OTHER_COMPONENTS = [
    {
        'name': 'CyAPI',
        'version': '2011',
        'supplier': 'Cypress Semiconductor',
        'url': 'https://www.infineon.com/',
        'license_name': 'Cypress Semiconductor license (EZ-USB development kit)',
        'where': 'compiled into CyUSB.dll (static library third_party/cypress-cyapi/lib/x64/CyAPI.lib)',
        'notice': (
            'Copyright (c) Cypress Semiconductor, 2011. All rights reserved.\n'
            'CyAPI comes from Cypress\'s EZ-USB development kit and is used under\n'
            'Cypress\'s license terms for it. Its license text is not in the\n'
            'repository this package was built from.'),
    },
    {
        'name': 'SHA-1 C++ class by Paul E. Jones',
        'version': '2009-06-22',
        'supplier': 'Paul E. Jones',
        'url': 'https://www.packetizer.com/security/sha1/',
        'license_name': 'Free to use, including in commercial products, without a fee',
        'where': 'compiled into elab-tsaot2.exe (app/auxiliary/sha1/)',
        'notice': (
            'Copyright (C) 1998, 2009 Paul E. Jones <paulej@packetizer.com>.\n'
            'All Rights Reserved.\n'
            'Its author\'s site says that the code "is entirely free and may be\n'
            'used in commercial products without a fee". Its license text is not\n'
            'in the repository this package was built from.'),
    },
]


def run(*args):
    return subprocess.run(args, check=True, capture_output=True, text=True).stdout


def app_version():
    with open(os.path.join(REPO, 'app', 'CMakeLists.txt')) as f:
        m = re.search(r'project\(elab-tsaot2 VERSION (\S+)', f.read())
    if not m:
        sys.exit('package-sbom: no version in app/CMakeLists.txt')
    return m.group(1)


def installed_files(pacman):
    """Every file pacman installed: {path: package}."""
    owner = {}
    for line in run(pacman, '-Ql').splitlines():
        pkg, _, path = line.partition(' ')
        if path and not path.endswith('/'):
            owner[path] = pkg
    return owner


def package_info(pacman, names):
    """pacman -Qi for each package: {name: {field: value}}."""
    info = {}
    for block in run(pacman, '-Qi', *names).split('\n\n'):
        fields, key = {}, None
        for line in block.splitlines():
            m = re.match(r'^(\S[^:]*?)\s*: (.*)$', line)
            if m:
                key = m.group(1)
                fields[key] = m.group(2).strip()
            elif key and line.startswith(' '):
                fields[key] += ' ' + line.strip()
        if 'Name' in fields:
            info[fields['Name']] = fields
    return info


def find_owner(rel, prefix, owner_by_lower):
    """The MSYS2 file a package file was copied from, and its package."""
    rel_l = rel.lower()
    direct = '%s/bin/%s' % (prefix.lower(), rel_l)
    if direct in owner_by_lower:
        return owner_by_lower[direct]
    # Qt plugins: windeployqt keeps the folder (platforms/qwindows.dll)
    matches = [v for k, v in owner_by_lower.items()
               if k.startswith(prefix.lower() + '/') and k.endswith('/' + rel_l)]
    return matches[0] if len(matches) == 1 else None


def upstream_name(pkg, pkg_prefix):
    return pkg[len(pkg_prefix):] if pkg.startswith(pkg_prefix) else pkg


def upstream_version(version):
    version = version.split(':', 1)[-1]          # epoch
    return version.rsplit('-', 1)[0]             # pkgrel


def licenses_of(fields):
    """CycloneDX licenses, and a line for the notices, from pacman's Licenses
    field. Its entries are separated by two spaces; "spdx:" marks an SPDX
    expression, and a scope before it ("documentation:spdx:...") a license of
    a part that the package does not ship, which only the notices mention."""
    text = fields.get('Licenses', '').strip()
    if not text or text == 'None':
        return [], 'unknown'
    exprs, names, scoped = [], [], []
    for entry in re.split(r'\s{2,}', text):
        if entry.startswith('spdx:'):
            exprs.append(entry[len('spdx:'):].strip())
        elif re.match(r'^[\w-]+:spdx:', entry):
            scope, _, expr = entry.partition(':spdx:')
            scoped.append('%s: %s' % (scope, expr.strip()))
        else:
            names += entry.split()
    if exprs and not names:
        expr = exprs[0] if len(exprs) == 1 else ' AND '.join('(%s)' % e for e in exprs)
        lic, line = [{'expression': expr}], expr
    else:
        names += exprs
        lic, line = [{'license': {'name': n}} for n in names], ', '.join(names)
    if scoped:
        line += ' (%s)' % '; '.join(scoped)
    return lic, line


def license_texts(pacman, pkg, prefix):
    """The license files a package installs, as (path, text)."""
    files = []
    for line in run(pacman, '-Ql', pkg).splitlines():
        path = line.partition(' ')[2]
        if path.endswith('/'):
            continue
        # share/licenses/, or a license file elsewhere in share/, such as
        # ICU's share/icu/<version>/LICENSE
        in_licenses = path.startswith(prefix + '/share/licenses/')
        named = re.search(r'/(LICEN[CS]E|COPYING|NOTICE)[^/]*$', path, re.IGNORECASE)
        if in_licenses or (named and path.startswith(prefix + '/share/')):
            files.append(path)
    texts = []
    for path in sorted(set(files)):
        with open(path, encoding='utf-8', errors='replace') as f:
            texts.append((os.path.relpath(path, prefix).replace(os.sep, '/'), f.read().strip()))
    return texts


def sha256(path):
    h = hashlib.sha256()
    with open(path, 'rb') as f:
        for chunk in iter(lambda: f.read(1 << 16), b''):
            h.update(chunk)
    return h.hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    parser.add_argument('package', help='the package folder')
    parser.add_argument('--compiled-in', action='append', default=[], metavar='PKG',
                        help='an MSYS2 package compiled into the application, without the '
                             'mingw-w64-<arch>- prefix (repeatable)')
    parser.add_argument('--prefix', default=os.environ.get('MINGW_PREFIX', '/ucrt64'),
                        help='the MSYS2 environment (default: $MINGW_PREFIX)')
    parser.add_argument('--package-prefix', default=os.environ.get('MINGW_PACKAGE_PREFIX',
                                                                   'mingw-w64-ucrt-x86_64'),
                        help='the MSYS2 package name prefix (default: $MINGW_PACKAGE_PREFIX)')
    parser.add_argument('--pacman', default='pacman', help=argparse.SUPPRESS)
    args = parser.parse_args()
    pkg_prefix = args.package_prefix + '-'
    version = app_version()

    owner = installed_files(args.pacman)
    owner_by_lower = {k.lower(): v for k, v in owner.items()}

    # Which MSYS2 package each file of the package comes from
    files_of = {}
    unknown = []
    for root, _, names in os.walk(args.package):
        for name in names:
            rel = os.path.relpath(os.path.join(root, name), args.package).replace(os.sep, '/')
            if OWN.fullmatch(rel):
                continue
            pkg = find_owner(rel, args.prefix, owner_by_lower)
            if pkg is None:
                unknown.append(rel)
            else:
                files_of.setdefault(pkg, []).append(rel)
    if unknown:
        sys.exit('package-sbom: no MSYS2 package installed these files of the package:\n  '
                 + '\n  '.join(sorted(unknown)))
    for name in args.compiled_in:
        files_of.setdefault(pkg_prefix + name, [])
    info = package_info(args.pacman, sorted(files_of))
    missing = sorted(set(files_of) - set(info))
    if missing:
        sys.exit('package-sbom: pacman has no information on ' + ', '.join(missing))

    components, notices = [], []
    for pkg in sorted(files_of, key=lambda p: upstream_name(p, pkg_prefix).lower()):
        fields = info[pkg]
        name = upstream_name(pkg, pkg_prefix)
        lic, lic_text = licenses_of(fields)
        files = sorted(files_of[pkg])
        where = ('compiled into elab-tsaot2.exe' if not files
                 else 'files: ' + ', '.join(files))
        comp = {
            'type': 'library',
            'bom-ref': 'msys2:' + pkg,
            'name': name,
            'version': upstream_version(fields['Version']),
            'description': fields.get('Description', ''),
            'purl': 'pkg:alpm/msys2/%s@%s?arch=%s' % (pkg, fields['Version'],
                                                      fields.get('Architecture', 'any')),
            'externalReferences': [
                {'type': 'website', 'url': fields['URL']} if fields.get('URL') else None,
                {'type': 'distribution', 'url': 'https://packages.msys2.org/packages/' + pkg},
            ],
            'properties': [{'name': 'msys2:package', 'value': '%s %s' % (pkg, fields['Version'])}]
                          + [{'name': 'elab-tsaot2:file', 'value': f} for f in files]
                          + ([{'name': 'elab-tsaot2:linkage', 'value': 'compiled in'}]
                             if not files else []),
        }
        comp['externalReferences'] = [r for r in comp['externalReferences'] if r]
        if lic:
            comp['licenses'] = lic
        if len(files) == 1:  # a component's hashes are those of its one file
            comp['hashes'] = [{'alg': 'SHA-256',
                               'content': sha256(os.path.join(args.package, files[0]))}]
        components.append(comp)
        texts = license_texts(args.pacman, pkg, args.prefix)
        if not texts:
            print('package-sbom: warning: %s installs no license file' % pkg, file=sys.stderr)
        notices.append({
            'title': '%s %s' % (name, comp['version']),
            'lines': ['Home page: %s' % fields.get('URL', 'unknown'),
                      'License: %s' % lic_text,
                      'In this package: %s' % where,
                      'MSYS2 package: %s %s (sources: https://github.com/msys2/MINGW-packages)'
                      % (pkg, fields['Version'])],
            'texts': texts,
        })

    for other in OTHER_COMPONENTS:
        components.append({
            'type': 'library',
            'bom-ref': 'other:' + other['name'],
            'name': other['name'],
            'version': other['version'],
            'supplier': {'name': other['supplier']},
            'licenses': [{'license': {'name': other['license_name']}}],
            'externalReferences': [{'type': 'website', 'url': other['url']}],
            'properties': [{'name': 'elab-tsaot2:linkage', 'value': other['where']}],
        })
        notices.append({
            'title': '%s (%s)' % (other['name'], other['version']),
            'lines': ['Home page: %s' % other['url'],
                      'License: %s' % other['license_name'],
                      'In this package: %s' % other['where']],
            'texts': [('', other['notice'])],
        })

    now = datetime.datetime.now(datetime.timezone.utc).replace(microsecond=0)
    app = {
        'type': 'application',
        'bom-ref': 'elab-tsaot2',
        'name': 'elab-tsaot2',
        'version': version,
        'licenses': [{'license': {'id': 'MIT'}}],
        'externalReferences': [{'type': 'vcs', 'url': REPO_URL}],
    }
    if os.environ.get('GITHUB_SHA'):
        app['properties'] = [{'name': 'elab-tsaot2:commit', 'value': os.environ['GITHUB_SHA']}]
    sbom = {
        'bomFormat': 'CycloneDX',
        'specVersion': '1.5',
        'serialNumber': 'urn:uuid:' + str(uuid.uuid4()),
        'version': 1,
        'metadata': {
            'timestamp': now.isoformat().replace('+00:00', 'Z'),
            'tools': {'components': [{'type': 'application', 'name': 'scripts/package-sbom.py',
                                      'externalReferences': [{'type': 'vcs', 'url': REPO_URL}]}]},
            'component': app,
        },
        'components': components,
        'dependencies': [{'ref': 'elab-tsaot2', 'dependsOn': [c['bom-ref'] for c in components]}]
                        + [{'ref': c['bom-ref'], 'dependsOn': []} for c in components],
    }
    with open(os.path.join(args.package, 'sbom.cdx.json'), 'w', newline='\n') as f:
        json.dump(sbom, f, indent=2)
        f.write('\n')

    out = ['elab-tsaot2 %s: third-party notices' % version, '',
           'This package contains or is built from the third-party software below. Each',
           'is listed with its version, home page, license and where it is in the',
           'package, followed by its license texts. elab-tsaot2 itself is under the MIT',
           'license (LICENSE).', '',
           'The libraries are linked dynamically: each DLL can be replaced by another',
           'build of the same library. The sources of the MSYS2 packages they come from',
           'are at https://github.com/msys2/MINGW-packages, with the source archive of',
           'each package release at https://repo.msys2.org/mingw/sources/.', '',
           'The same list, machine-readable, is in sbom.cdx.json (CycloneDX).', '']
    out.append('Contents')
    for i, n in enumerate(notices, 1):
        out.append('  %d. %s' % (i, n['title']))
    for i, n in enumerate(notices, 1):
        out += ['', '=' * 78, '%d. %s' % (i, n['title']), '=' * 78] + n['lines']
        for path, text in n['texts']:
            out += ['', '--- %s ---' % path if path else '---', '', text]
    with open(os.path.join(args.package, 'THIRD-PARTY-NOTICES.txt'), 'w',
              newline='\r\n', encoding='utf-8') as f:
        f.write('\n'.join(out) + '\n')
    print('package-sbom: %d components (%d from MSYS2) for elab-tsaot2 %s'
          % (len(components), len(components) - len(OTHER_COMPONENTS), version))


if __name__ == '__main__':
    main()
