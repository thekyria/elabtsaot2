# Contributing to elabtsaot2

Thanks for contributing. This page covers how to build, check and propose a
change.

## Layout

- `app/`: the application (C++, Qt, CMake), with its tests in `app/tests/`
- `cyusb/`: the CyUSB wrapper DLL (C++, MSVC, CMake)
- `third_party/cypress-cyapi/`: Cypress's CyAPI headers and libraries, vendored as is

## Building and testing

The [README](README.md) lists the dependencies and the build steps for
Linux and for Windows with MSYS2, and how to run the tests in `app/tests/`.
[`cyusb/README.md`](cyusb/README.md) covers the wrapper.

Before opening a pull request, build the application and run the tests:

```bash
cmake -S app -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

When you change behaviour in the application's core, add or update a test in
the test program of its area, `app/tests/tst_<area>.cpp`: `powerflow`, `io`,
`scenario`, `simulator`, `emulator`, `gui`, `examples` or `auxiliary`.
Helpers that more than one of them uses go in
`app/tests/testsupport.{h,cpp}`. A new area is a new file, added to the list
in `app/CMakeLists.txt`. To run one program, or one of its tests:

```bash
ctest --test-dir build -R tst_simulator --output-on-failure
build/tst_simulator simulatorSwRegression
```

## Checks

CI runs these on every pull request, and on `master` after a merge; running
them first saves a round trip. The App and cyusb workflows (`app.yml`,
`cyusb.yml`) run only when something they build or check with changes. A new
commit on a pull request cancels the App, cyusb and pre-commit runs for the
previous one. Nothing runs on a branch without a pull request; to run a
workflow there, start it by hand (Actions > the workflow > Run workflow).

### pre-commit

```bash
pip install pre-commit
pre-commit install
```

The hooks then run on the files of each commit: whitespace, line endings,
YAML and JSON syntax, large files, merge markers, gitleaks, codespell, zizmor
(insecure workflows), actionlint (workflow syntax), ruff and shellcheck (bugs
in the Python and shell scripts; ruff's rules are in `ruff.toml`), and commented-out `#include` or `using` lines (delete
those instead). zizmor requires actions other than GitHub's own to be pinned to
a commit SHA.
`pre-commit run --all-files` runs them on everything. If codespell flags a
word that must stay as it is, such as a name in a file format, add it to
`.codespellrc` rather than skipping the hook.

### clang-tidy

`.clang-tidy` holds the settings: bugprone, the clang static analyzer, the
C++ Core Guidelines and const correctness (below), minus the checks listed
there with their reasons. CI treats every finding as an error. The CMake
build writes the compile database (`compile_commands.json`) that clang-tidy
reads:

```bash
cmake -S app -B build
cmake --build build
clang-tidy -p build app/path/to/file.cpp
```

### Includes

Each file, source or header, includes the headers that declare what it
uses, and no others ("include what you use"): a header that arrives through
another header does not count. CI checks this with
`scripts/check-includes.py`, which runs `clang-include-cleaner` (from the
`clang-tools` package):

```bash
scripts/check-includes.py -p build app/path/to/file.cpp app/path/to/file.h
```

It names the header to add. For Qt it names the file (`<qwidget.h>`):
include the class header (`<QWidget>`) as usual. If a file needs an include
for a reason the tool cannot see, end the line with `// IWYU pragma: keep`
and say why. Unused `using` declarations are a clang-tidy check (`misc-unused-using-decls`).
Unused functions are not checked automatically; please remove code you
leave without callers.

### cppcheck

CI runs cppcheck on `app/` and `cyusb/`, and fails on warning, performance
and portability findings. The command for `app/` is in the `cppcheck` job
of `.github/workflows/app.yml`; it needs no build. If a finding is
intentional, suppress it on the line above with a comment that says why:

```cpp
// The resistance is split evenly between the near and far ends
// cppcheck-suppress duplicateAssignExpression
```

### Unused functions

The same job fails on functions in `app/` that nothing calls:

```bash
scripts/check-unused-functions.py
```

It runs cppcheck's `unusedFunction` check over the application and its
tests, so a function only the tests call counts as used. It leaves out what
cppcheck cannot see being called: virtual functions and overrides, and the
tests' slots. It takes about a minute, as cppcheck checks this only over
the whole program at once. Remove what it reports; a function unused on
purpose is kept with a `// cppcheck-suppress unusedFunction` comment, saying
why, on the line above it.

Connect signals and slots with member-function pointers, which the compiler
checks and cppcheck sees as uses:

```cpp
connect(button, &QPushButton::clicked, this, &MainWindow::loadSlot);
connect(spinBox, qOverload<int>(&QSpinBox::valueChanged), this, &Editor::tapSlot);
```

The check fails on the string-based `SIGNAL()` and `SLOT()` macros, which
hide the call from cppcheck and fail only at run time.

cppcheck matches functions by name, not by class, so a dead function is not
reported while another function of the same name is used, or has the name
of a virtual function.

### Const correctness

What is not modified is `const`: local variables, references and pointers to
things that are only read, and member functions that change neither their
object nor what it owns. The const goes on the right, as in the rest of the
code (`Bus const& bus`). CI fails on what these find:

- clang-tidy (see above): local variables, member functions, pointer
  parameters, and casts that drop const.
- `scripts/check-const.py`, which runs cppcheck: references, pointers and
  parameters that can refer to const.

```bash
scripts/check-const.py --std=c++20 --library=qt \
  $(find app -type d -not -path 'app/resources*' -printf '-I%p ') app
```

clang-tidy can add most of the missing ones itself: add
`--checks='-*,misc-const-correctness' --fix` to its command. The tools do not
see everything: a member function that only calls through a pointer member,
or an unmodified argument passed on to a function that takes a non-const
reference, is up to you and the reviewer. A slot or other command that
changes a widget or the emulator through a pointer stays non-const, even
though it would compile as const.

### Compile-time evaluation (constexpr, constinit, consteval)

What the compiler can work out is worked out at compile time. CI fails on
constants, variables with static storage and functions that could be
`constexpr` or `constinit` but are not:

```bash
sudo apt install python3-clang
scripts/check-constexpr.py -p build app/emulator_hw/encoder.cpp
```

`build` is a configured build directory, as for clang-tidy. `--fix` makes the
changes. The script tries each candidate with the compiler, as no released
clang-tidy check does this; see the script for what it leaves out. To know:

- A function defined in a `.cpp` file but declared in a header has to move to
  the header to be `constexpr`.
- `constexpr` only says that a function *can* run at compile time. Add a
  `static_assert` on a result to the tests to make sure that it does, with
  every compiler.
- Math functions such as `std::sqrt` and `std::floor` are not `constexpr`
  before C++23, even where a compiler accepts them.
- `consteval`, for functions that must never run at run time (such as
  `auxiliary::lowBits`), is a choice the script does not make for you. Once
  chosen, the compiler enforces it at every call.
- Something that has to stay as it is gets a `// not-constexpr: <why>` comment.

### Complexity (lizard)

CI fails if a function in `app/` or `cyusb/` has a cyclomatic complexity
above 15. Functions in `app/` that were already above it are listed in
`whitelizard.txt` and not checked; remove a line once its function is
simplified, and split a new complex function rather than adding it there.
`cyusb/` has no such list. To run the check locally,
with [uv](https://docs.astral.sh/uv/):

```bash
uvx lizard app -C 15 -w -W whitelizard.txt
cd cyusb && uvx lizard src include test -C 15 -w
```

For an HTML report of every function (CI uploads the same report as the
`lizard-report` artifact of each run, and `cyusb-lizard-report` for
`cyusb/`):

```bash
uvx --with jinja2 lizard app --html > complexity.html
```

### Sanitizers

A CI job builds with AddressSanitizer and UndefinedBehaviorSanitizer and runs
the tests; a memory error, a leak or undefined behaviour fails them. It needs
GCC or Clang on Linux or macOS (MinGW's GCC has no sanitizer runtime; on
Windows, use WSL). With Ubuntu's Qwt for Qt 5, use GCC 14 or Clang as above:

```bash
cmake -S app -B build-san -DCMAKE_BUILD_TYPE=Debug -DELABTSAOT2_SANITIZE=ON
cmake --build build-san
ctest --test-dir build-san --output-on-failure
```

### Fuzzing

The fuzzers in `app/fuzz/` give the importers broken and unusual files and
look for a crash, with the sanitizers above. Each is for one file format; so
far that is the power system XML (`fuzz_powersystem.cpp`). They need Clang on
Linux (on Ubuntu, the packages `clang`, `llvm` and `libclang-rt-18-dev`):

```bash
cmake -S app -B build-fuzz -DCMAKE_BUILD_TYPE=RelWithDebInfo \
  -DCMAKE_CXX_COMPILER=clang++ -DELABTSAOT2_SANITIZE=ON -DELABTSAOT2_FUZZ=ON
cmake --build build-fuzz --target fuzz_powersystem
mkdir -p corpus
build-fuzz/fuzz_powersystem -fork=4 -max_total_time=300 corpus \
  app/fuzz/corpus/powersystem
```

It keeps the files that reach new code in `corpus/`. On a crash it stops and
writes the file that caused it to `crash-...`; `build-fuzz/fuzz_powersystem
crash-...` runs only that file. Fix the cause and add a test for it. CI
(`fuzz.yml`) fuzzes for two minutes on a pull request that changes an importer
or the power system, and for half an hour every week.

To add a format, write `app/fuzz/fuzz_<format>.cpp`, add it to the list at the
end of `app/CMakeLists.txt` and to the matrix in `fuzz.yml`, and put one or
more small valid files in `app/fuzz/corpus/<format>/`.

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

## Releasing

1. In a pull request, run `python3 scripts/prepare-release.py <VERSION>`. It
   sets the version in `app/CMakeLists.txt` and moves the `[Unreleased]`
   entries of `CHANGELOG.md` into a `[<VERSION>]` section.
2. Merge it. The Release workflow (`.github/workflows/release.yml`) runs the
   App workflow on the merge commit, then tags it `v<VERSION>` and creates
   the GitHub Release, with that changelog section as the notes and the
   Windows package and its SHA-256 checksum attached.

The released package can send crash reports to Sentry. For that, the
repository has the Actions variable `SENTRY_DSN` (the project key, which is
public, as it is in every package) and the secret `SENTRY_AUTH_TOKEN` (an
organization token), with which the workflow gives Sentry the package's debug
symbols before it publishes the release. If the upload fails, there is no
release; run the workflow's failed jobs again. A fork without the variable
releases a package that does not ask for crash reports and cannot send them.

Add user-facing changes to the `[Unreleased]` section of `CHANGELOG.md` as
you make them.

The application and the CyUSB library have their own versions. The release
version above is the application's. Raise the library's, in
`cyusb/CMakeLists.txt`, in the pull request that changes `cyusb/`: the major
number when its interface changes incompatibly, the minor one for an addition
and the last for a fix. Both are shown in "Help > About".

## Reporting issues

Include what you expected, what happened, steps to reproduce, your platform
and Qt version, and any error output. For security problems, follow
[SECURITY.md](SECURITY.md) instead.
