# Contributing to elabtsaot2

Thanks for contributing. This page covers how to build, check and propose a
change.

## Layout

- `app/`: the application (C++, Qt, qmake), with its tests in `app/tests/`
- `cyusb/`: the CyUSB wrapper DLL (C++, MSVC, CMake)
- `third_party/cypress-cyapi/`: Cypress's CyAPI, vendored as is

## Building and testing

The [README](README.md) lists the dependencies and the build steps for
Linux and for Windows with MSYS2, and how to run the tests in `app/tests/`.
[`cyusb/README.md`](cyusb/README.md) covers the wrapper.

Before opening a pull request, build the application and run the tests:

```bash
mkdir build-tests && cd build-tests
qmake ../app/tests/tests.pro
make
make check
```

When you change behaviour in the application's core, add or update a test in
`app/tests/tst_core.cpp`.

## Checks

CI runs these on every push and pull request; running them first saves a
round trip.

### pre-commit

```bash
pip install pre-commit
pre-commit install
```

The hooks then run on the files of each commit: whitespace, line endings,
YAML and JSON syntax, large files, merge markers, gitleaks and codespell.
`pre-commit run --all-files` runs them on everything. If codespell flags a
word that must stay as it is, such as a name in a file format, add it to
`.codespellrc` rather than skipping the hook.

### clang-tidy

`.clang-tidy` holds the settings, and `app/.clang-tidy` turns off a few
checks the old code fails in bulk. The CMake build writes
`compile_commands.json` itself:

```bash
cmake -S app -B build-cmake
clang-tidy -p build-cmake app/path/to/file.cpp
```

qmake writes no compile database, so with qmake record one with
[Bear](https://github.com/rizsotto/Bear):

```bash
mkdir build && cd build
qmake ../app/elab-tsaot2.pro
bear -- make
clang-tidy -p . ../app/path/to/file.cpp
```

## Code style

- C++ uses 2-space indents; `.editorconfig` has the details.
- Some files use CRLF line endings and some LF. Keep each file's endings as
  they are.
- Keep changes focused, and leave unrelated clean-ups for their own pull
  request.
- The application should keep building with Qt 5.15 and Qt 6.

## Pull requests

Describe what changed, why, and how you tested it. Say what you could not
test, for example anything that needs the emulator hardware.

[`.github/CODEOWNERS`](.github/CODEOWNERS) requests a review from the
maintainer.

## Reporting issues

Include what you expected, what happened, steps to reproduce, your platform
and Qt version, and any error output. For security problems, follow
[SECURITY.md](SECURITY.md) instead.
