# Third-party notices

elab-tsaot2 is under the MIT license ([LICENSE](LICENSE)). It uses the
third-party software below, under the licenses shown.

## In the Windows package

The Windows package of each release has the complete list, generated from
the package itself:

- `THIRD-PARTY-NOTICES.txt`: every third-party component, with its exact
  version, home page and license, and the license texts;
- `sbom.cdx.json`: the same list as a software bill of materials
  (CycloneDX 1.5), also published next to the package on the release page.

[`scripts/package-sbom.py`](scripts/package-sbom.py) writes both when CI
builds the package, from what MSYS2's `pacman` says installed each file.
Besides the libraries below, the package has their own dependencies from
MSYS2, such as the GCC runtime and ICU.

## Libraries

The application links these. On Linux they come from the system; the
Windows package ships them as DLLs (Boost is header-only and compiled in).

| Library | Used for | License |
| --- | --- | --- |
| [Qt](https://www.qt.io/) 5.15 or 6 (Core, Gui, Widgets, Xml, Svg; Test for the tests) | the user interface, XML | LGPL-3.0-only (or GPL-2.0/GPL-3.0) |
| [Qwt](https://qwt.sourceforge.io/) 6 | plots | Qwt License 1.0 (LGPL-2.1 with exceptions) |
| [Boost](https://www.boost.org/) | matrices (uBLAS), graphs, random numbers | BSL-1.0 |
| [LAPACK and BLAS](https://www.netlib.org/lapack/) | the power flow's linear algebra | BSD-3-Clause |
| [libxml2](https://gitlab.gnome.org/GNOME/libxml2) | checking XML files against their schemas | MIT |

The libraries are linked dynamically, so each can be replaced by another
build of it.

## In this repository

| Code | Where | Used in | License |
| --- | --- | --- | --- |
| CyAPI, by Cypress Semiconductor | [`third_party/cypress-cyapi/`](third_party/cypress-cyapi/) | `CyUSB.dll`, linked statically | Cypress's license for its EZ-USB development kit |
| SHA-1 class, by Paul E. Jones | [`app/auxiliary/sha1/`](app/auxiliary/sha1/) | the application, to fingerprint simulation results | See below |

**CyAPI**: "Copyright (c) Cypress Semiconductor, 2011. All rights reserved."
It comes from Cypress's EZ-USB development kit, unchanged, and is used under
Cypress's terms for it. Its license text is not in this repository.

**SHA-1 class**: "Copyright (C) 1998, 2009 Paul E. Jones. All Rights
Reserved." Its author's site, <https://www.packetizer.com/security/sha1/>,
says that the code "is entirely free and may be used in commercial products
without a fee". Its license text is not in this repository.
