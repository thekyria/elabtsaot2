# Security Policy

## Supported Versions

Fixes go into `master` and the next release. Older releases are not
patched.

## Reporting a Vulnerability

Please do not open a public issue for a security problem. Report it
privately through
[GitHub Security Advisories](https://github.com/thekyria/elabtsaot2/security/advisories/new).

Include:

- what the problem is and what an attacker could do with it
- the commit, platform and Qt version you used
- steps or a file that reproduces it

## Response

This is a personal project maintained on a best-effort basis. Expect an
acknowledgement within 14 days. How fast a fix follows depends on severity
and on the maintainer's time; there are no guaranteed timelines.

## Scope

ELAB-TSAOT2 is a desktop application. It has no network access, with one
exception: the released Windows package sends crash reports to Sentry, if the
user agreed. See
[Crash reports](README.md#crash-reports-sentry) for what they contain.

The main concerns are:

- the files it reads: power systems, schematics, mappings, scenarios and
  calibration data in XML or CSV, which may come from someone else. A file
  that crashes the application or corrupts memory is in scope.
- the files it writes when exporting
- crash reports: anything sent without the user's agreement, or a secret in a
  report that the application could have left out
- loading `CyUSB.dll`, and the CyUSB wrapper in `cyusb/`

Cypress's CyAPI in `third_party/cypress-cyapi/` is vendored as is; problems
in it are in scope only where this project can work around them.

## Security Measures

On pull requests and on `master`, CI runs:

- clang-tidy, cppcheck and a complexity check (lizard) on `app/` and
  `cyusb/`
- gitleaks on the new commits, plus a weekly scan of the whole history
- CodeQL on the C++, Python and workflow files, also weekly
- zizmor and actionlint on the workflow files
- ruff and shellcheck on the Python and shell scripts
- a fuzzer on the import of power system files, also weekly

Every week, Grype also looks up the libraries of the latest release in
vulnerability databases.
- the application's tests on Linux and Windows

Dependabot keeps the GitHub Actions up to date. Actions other than GitHub's
own are pinned to a commit SHA.
