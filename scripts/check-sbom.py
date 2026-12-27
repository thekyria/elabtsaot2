#!/usr/bin/env python3
"""Check the SBOM and the third-party notices of a package.

Usage: scripts/check-sbom.py PACKAGE_FOLDER

Fails unless PACKAGE_FOLDER/sbom.cdx.json is valid CycloneDX 1.5 (strict
schema validation, with cyclonedx-python-lib[json-validation]), every
component in it has a license, and PACKAGE_FOLDER/THIRD-PARTY-NOTICES.txt has
a section for each component.
"""

import json
import os
import sys

from cyclonedx.schema import SchemaVersion
from cyclonedx.validation.json import JsonStrictValidator


def main(folder):
    sbom_path = os.path.join(folder, 'sbom.cdx.json')
    with open(sbom_path, encoding='utf-8') as f:
        text = f.read()
    errors = JsonStrictValidator(SchemaVersion.V1_5).validate_str(text)
    if errors:
        sys.exit('%s is not valid CycloneDX 1.5: %s' % (sbom_path, errors))
    sbom = json.loads(text)
    with open(os.path.join(folder, 'THIRD-PARTY-NOTICES.txt'), encoding='utf-8') as f:
        notices = f.read()
    problems = []
    for comp in sbom['components']:
        title = '%s %s' % (comp['name'], comp['version'])
        if not comp.get('licenses'):
            problems.append('%s has no license' % title)
        if comp['name'] not in notices:
            problems.append('%s is not in THIRD-PARTY-NOTICES.txt' % title)
    if problems:
        sys.exit('\n'.join(problems))
    app = sbom['metadata']['component']
    print('%s %s: %d components, valid CycloneDX 1.5, all in the notices'
          % (app['name'], app['version'], len(sbom['components'])))
    for comp in sbom['components']:
        lic = comp['licenses'][0]
        lic = lic.get('expression') or lic['license'].get('id') or lic['license'].get('name')
        print('  %-28s %-14s %s' % (comp['name'], comp['version'], lic))


if __name__ == '__main__':
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    main(sys.argv[1])
