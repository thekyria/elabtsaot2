# Changelog

All notable changes to ELAB-TSAOT2 are documented here.

The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and versions follow [Semantic Versioning](https://semver.org/).

## [Unreleased]

### Security

- CI runs CodeQL and zizmor. Third-party GitHub Actions are pinned to a commit.

### Added

- CI runs actionlint, ruff and shellcheck, and reports test coverage.
- A weekly scan of the latest release's SBOM for known vulnerabilities.
- CI fuzzes the import of power system files.

### Fixed

- Opening a power system file in which a branch, generator or load names a bus
  that does not exist closed the application. The file is now rejected.

## [2.3.0] - 2026-12-30

### Added

- "Help > About" shows the versions of the application and of the CyUSB
  library, the license, and the third-party notices: in the Windows package
  the complete list with the license texts, elsewhere the summary in
  `THIRD-PARTY-NOTICES.md`. The menu entry did nothing before. The versions
  are also printed when the application starts.
- The CyUSB library has its own version, now 1.1.0, set in
  `cyusb/CMakeLists.txt`, which the new `CyUSBVersion()` function of the DLL
  returns. A `CyUSB.dll` built from older sources has to be rebuilt.
- The application can send a report to the developer, through
  [Sentry](https://sentry.io/), when it crashes. It asks when it starts and
  says what a report contains; nothing is recorded or sent without agreement.
  "Help > Crash reports" changes the answer. Only the released Windows package
  can do this, or a build with `-DELABTSAOT2_SENTRY=ON` and a project key.
- CI checks that a crash of the packaged application gives a report that shows
  where it crashed, without secrets from its environment.

### Changed

- The released Windows package is built with Clang (MSYS2 CLANG64) instead of
  GCC, which the Sentry SDK does not support.

## [2.2.0] - 2026-12-27

### Added

- A CI check for functions that nothing calls
  (`scripts/check-unused-functions.py`): cppcheck's `unusedFunction` check
  over `app/`, leaving out virtual functions and the tests' slots. It also
  fails on `SIGNAL()`/`SLOT()`, which hide calls from cppcheck.
- Const correctness checks in CI: clang-tidy for local variables, member
  functions and pointer parameters, and cppcheck (`scripts/check-const.py`)
  for references, pointers and parameters that can refer to const.
- A CI check for what could be `constexpr` or `constinit` but is not
  (`scripts/check-constexpr.py`), and compile-time tests of the hardware
  model.

### Changed

- Constants, lookup tables, small helpers and the hardware model's value
  classes (`DAC`, `Potentiometer`, `Node`, `EmulatorBranch`, `Load`) are
  `constexpr`, and mutable static variables `constinit`.
- Signals and slots are connected with member-function pointers
  (`&Class::name`) instead of the `SIGNAL()`/`SLOT()` strings: the compiler
  checks every connection, where a typo used to fail only at run time with a
  warning.
- `app/` and `cyusb/` are const correct as far as these checks and a manual
  review can tell. In the CyUSB interface (`cyusb.h`) the functions that only
  read are now `const` and `addWriteCommand()` takes its data as pointer to
  const; the binary interface does not change.
- The tests are split by area into six Qt Test programs (`tst_powerflow`,
  `tst_io`, `tst_scenario`, `tst_simulator`, `tst_examples`,
  `tst_auxiliary`), which replace `tst_core`. `ctest` runs them in parallel
  with `-j` and names the area that fails.
- New test programs for the emulator model (`tst_emulator`) and the editors
  (`tst_gui`).
- Validating the fitting of a power system on the emulator now checks it. An
  element that is not fitted, or that needs a resistance out of range, is
  printed and stops the run; before, validation always succeeded.
- The App, cyusb and pre-commit workflows in CI run once per commit of a pull
  request instead of twice, and a new commit cancels the runs for the previous
  one. They no longer run by themselves on a branch without a pull request.

### Fixed

- Panning a zoomed-out view (Alt + drag) ran away: the schematic, mapper,
  fitter and results viewers scaled before translating, so each mouse move
  multiplied the offset by 1 - 1/zoom (-3 at the zoom-out limit) until the
  coordinates overflowed. This was the old "large zoom-out and pan crashes"
  note. They now translate first, which is what their zoom-fit and grid
  code already assumed.
- Zoom to fit in the schematic set a too-small zoom to the maximum instead
  of the minimum, and divided by zero on an empty schematic.
- The DC power flow used only the first slack bus's angle; with several, it
  now counts all of them. A system with no slack bus fails with code 3 in
  both power flow methods, instead of a singular matrix (Newton-Raphson) or
  an out-of-bounds read (DC).
- Exporting results that have no data column wrote about two billion empty
  lines and seemed to hang. It now writes the header and an empty data
  section.
- Exporting results no longer flushes the file and processes window events
  after every value, which made large exports slow and let the results be
  changed while they were being written.
- Calibration results are copied to the emulator only if they have the same
  slices, each with the same atoms; before, a calibration with fewer slices
  was read past its end.
- The DAC gain sent to the emulator used the ADC gain correction for its real
  part. Results from the emulator can change slightly.
- A scenario whose stability could not be checked was shown as "STABLE". It is
  now shown as "NOT CHECKED".
- The mapper offered branches a diagonal interslice link that the emulator
  hardware leaves unconnected. A mapping that uses it is now invalid.
- The power system log lists the power and current of each branch, one branch
  per line. The values were missing and all branches were on one line.
- "Edit element" with nothing selected in the schematic, and removing an
  element that a schematic or mapping does not have, no longer crash.
- `DAC::set_out()` with `force` and a value above the maximum set the highest
  tap but reported an error. It now reports success, as it does for a value
  below the minimum.
- The transient stability view leaked the pens of its markers on every repaint.

### Removed

- The prebuilt 32-bit `CyUSB.dll`, `CyUSBd.dll` and their `.lib`, `.exp` and
  `.pdb` files in `cyusb/lib/`, which nothing in CI used and which could not
  be checked against the sources. A build with `-DELABTSAOT2_CYUSB=ON` links a
  `CyUSB.dll` built from `cyusb/`, and says how if there is none.
- The parts of Cypress's CyAPI that the build does not use: its manual, its
  sample projects and its Borland C++ Builder library. Only the headers and
  the MSVC `CyAPI.lib` are kept in `third_party/cypress-cyapi/`, so less of
  Cypress's material is redistributed while its license text is missing.
- Ten functions that nothing called, found by the new check:
  `DAC::resolution`, `Potentiometer::set_swA`, the four
  `Node::set_*_pot_*_swA` setters, `PwsMapperModel::display_hints`,
  `MainWindow::con`, `TabularPowersystemEditor::collapseAll` and
  `TabularPowersystemView::collapseView`.
- `MainWindow::mmdChangedSlot`, which only a commented-out connect named.
- `TDResultIdentifier::variableToString` and the table
  `Potentiometer::_rw_trend`, which nothing used.

## [2.1.0] - 2026-12-27

### Added

- CMake build (`app/CMakeLists.txt`) for Linux and Windows (MSYS2), with Qt 6
  or Qt 5.15.
- A runnable 64-bit Windows package built in CI, with Qt 6 and the CyUSB
  driver wrapper (`CyUSB.dll`).
- The CyUSB wrapper (`cyusb/`) and the Cypress CyAPI it builds against
  (`third_party/cypress-cyapi/`) now live in this repository, with their own
  CMake build and CI.
- Core tests (`app/tests/`) for power flow, the XML importers and exporters,
  scenarios and the software time-domain simulator, run with `ctest`.
- A usage overview in the README.
- CI on Linux and Windows, each with Qt 5 and Qt 6, clang-tidy (bugprone, clang static analyzer,
  C++ Core Guidelines, modernize and performance checks), codespell, gitleaks, pre-commit and
  Dependabot.
- `CONTRIBUTING.md`, `SECURITY.md` and this changelog, and a Release
  workflow that publishes the Windows package.
- CMake option `ELABTSAOT2_WERROR` to treat compiler warnings as errors;
  CI builds with it on.
- A Clang build in CI, with warnings as errors.
- An MSVC build in CI (Qt 6, warnings as errors), and README steps for it.
- The MSVC build can use CyUSB (`-DELABTSAOT2_CYUSB=ON`); CI builds it so.
- Example projects (`app/examples/`): 5-, 18- and 59-bus power systems with
  fault scenarios, from the original test cases, and the WSCC 9-bus system.
  The tests load them, and check the 9-bus power flow against its published
  solution. The Windows package includes them.
- `scripts/convert-v1-powersystem.py` converts power systems from the
  application's first XML format (before October 2013) to the current one.
- cppcheck on `app/` in CI (it already ran on `cyusb/`).
- A software bill of materials and third-party notices in the Windows
  package: `sbom.cdx.json` (CycloneDX 1.5, also attached to each release)
  and `THIRD-PARTY-NOTICES.txt` with every component's version, license and
  license texts, generated in CI from the package itself
  (`scripts/package-sbom.py`, checked by `scripts/check-sbom.py`).
  `THIRD-PARTY-NOTICES.md` lists the libraries and vendored code in the
  repository.
- A test against results from 2012: a 59-bus case simulated in May 2012
  (`app/tests/data/laurent59-2012/`) is simulated again and compared with
  them, and with today's results at 1 s and 5 s.
- Include what you use: every source file and header in `app/` and `cyusb/`
  now includes the headers it uses directly (about 700 includes added), and
  CI fails on a missing or unused include (`scripts/check-includes.py`, with
  clang-include-cleaner).
- CI checks against unused code: unused `using` declarations (clang-tidy)
  and a pre-commit hook against commented-out includes and
  using-declarations.
- A complexity check on `app/` and `cyusb/` in CI (lizard): new functions must keep a
  cyclomatic complexity of 15 or less.
- CMake option `ELABTSAOT2_SANITIZE` to build with AddressSanitizer and
  UndefinedBehaviorSanitizer; a CI job runs the start-up check and the tests
  with it.
- Environment variable `ELABTSAOT2_QUIT_AFTER_MS`: the application quits after
  that many milliseconds, so start-up checks can end it normally and check for
  leaks at exit. The sanitizer CI job uses it, so its start-up check now also
  checks for leaks.

### Changed

- Results digests (SHA-1) are computed with Qt's `QCryptographicHash`
  instead of a vendored SHA-1 class whose license text was missing. The
  digests are the same, in the same form: tests check them against the
  FIPS 180-1 vectors, inputs around the block size, and an example project
  whose digest the old class computed.
- Stability checks and critical clearing times judge a scenario by the
  largest angle between any two machines, not by each machine's angle from
  0 rad. The old criterion counted the drift all machines share when none
  acts as an infinite bus (the WSCC 9-bus system was "unstable" after any
  fault), and the reference machine's own angle. The 5-, 18- and 59-bus
  examples give the same results; the 1.1-model test case's critical
  clearing time rises from about 0.47 s to 0.59 s.
- The application is built as C++20 (was C++17); `M_PI` is replaced by
  `std::numbers::pi`. With Ubuntu's Qwt 6.1 (Qt 5) it needs GCC 14 or
  Clang.
- Ported from Qt 4 to Qt 5.15 and Qt 6; Windows-only calls replaced.
- XML schema validation uses libxml2 instead of QtXmlPatterns, and the XML
  importers use QXmlStreamReader.
- Boost is used header-only: timings use `std::chrono` instead of the
  `boost::timer` library, so building no longer needs Boost's compiled
  libraries.
- The repository is split into `app/`, `cyusb/` and `third_party/`.
- The Windows package leaves out the Qt network plugins.

### Fixed

- Results imported from a `.res` file could not be exported and imported
  again: the import dropped the new line that ends the digest, so the export
  wrote the digest and the next section marker on one line.
- The console leaked the font it sets on its output box.
- The main window was never deleted at exit, and the calibration editor leaked
  four of its widget lists.
- The software simulator left a bus shorted after a fault when its load was
  not constant impedance: the load's admittance grew without bound as the
  fault pulled the voltage to zero. Below 0.7 pu, loads are now modelled as
  constant impedance.
- A fault with zero resistance or reactance made the software simulator work
  with infinite admittances, and its results then depended on the compiler
  (the MSVC build and GCC disagreed on whether the 59-bus example is stable).
  Values below 1e-6 pu are now taken as 1e-6 pu, which gives the same results
  as the zero-impedance limit.
- A fault in the middle of a branch leaked the bus and two branches the
  software simulator adds for it (found by AddressSanitizer).
- Deleting a bus together with its branches, generators and loads moved an
  iterator before the start of the list when the first one matched.
- USB errors from CyUSB were ignored; they are now reported.
- The results request dialog buttons did nothing with Qt 6.
- Bugs found by the tests, clang-tidy and the clang static analyzer,
  including unchecked return codes, a use of an unset generator pointer, a
  missing error check in DC power flow fitting, and a memory leak in the
  node dialog.
- Importing a mapping or a scenario set leaked a temporary copy of it on
  every import (found by AddressSanitizer).
- The mapper model freed its arrays with `delete` instead of `delete[]`,
  and two string helpers leaked their buffers.
- The raw read and write dialogs of the emulator hardware editor kept a
  reference to a constructor argument and read it after it was gone; they
  now keep a copy of the device count.
- Warnings from Clang: bitwise operators on booleans, mismatched
  `class`/`struct` declarations, unused constants and fields, and a
  self-assignment. Boost uBLAS's use of the deprecated `std::iterator` is
  hidden from Clang for uBLAS only.
- Bugs found by cppcheck: the schematic editor and mover dereferenced a
  null element after logging that its lookup failed, the results bank editor
  leaked its header labels, and the XML exporter printed unsigned ids with
  `%d`.
- Branches between two slices on the first column of the emulator grid were
  not recognised as left-extension branches: their mapping failed, and so
  did time-domain scenarios with an event on them. A check compared the
  column pointer with null instead of the column with 0.
- An event's two extra double arguments (a fault's resistance and reactance)
  came back swapped when the event was made with its constructor: the
  setters and getters of `double_arg_1` and `double_arg_2` used each other's
  member. Events read from XML or edited in the scenario editor were not
  affected.
- Typos in comments and messages.

### Removed

- The vendored SHA-1 class (`app/auxiliary/sha1/`), replaced by Qt's.
- The qmake build: CMake is now the only build.
- The `ELABTSAOT2_NOSPIES` build option and its code: that variant had not
  compiled since 2013.
- Unused code in `app/`: 50 functions that nothing called, two unused GUI
  classes (`FitterEmuTab`, `SchematicMover`), two members that were written
  but never read, an unused constant, and unused includes and
  using-declarations, as well as commented-out ones.

[Unreleased]: https://github.com/thekyria/elabtsaot2/compare/v2.3.0...HEAD
[2.3.0]: https://github.com/thekyria/elabtsaot2/compare/v2.2.0...v2.3.0
[2.2.0]: https://github.com/thekyria/elabtsaot2/compare/v2.1.0...v2.2.0
[2.1.0]: https://github.com/thekyria/elabtsaot2/compare/v2.0.0...v2.1.0
