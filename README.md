# elabtsaot2
The v2 of Elab-TSAOT, a Power System Transient Stability Analysis &amp; Optimization Tool written in C++

## Layout

- [`app/`](app/): the application (Qt, CMake)
- [`cyusb/`](cyusb/): the CyUSB wrapper DLL that talks to the FPGA emulator
  over USB (MSVC, CMake)
- [`third_party/cypress-cyapi/`](third_party/cypress-cyapi/): Cypress's CyAPI,
  which `cyusb/` builds on (under Cypress's own license)

Each part has its own CI workflow in `.github/workflows/`: `app.yml` and
`cyusb.yml`. `pre-commit.yml` and `gitleaks.yml` check the whole repository,
and `release.yml` publishes releases. See [CONTRIBUTING.md](CONTRIBUTING.md)
for how to run the checks locally.

## Download

[Releases](https://github.com/thekyria/elabtsaot2/releases) carry a 64-bit
Windows package (`elab-tsaot2-vX.Y.Z-windows-x64.zip`): unzip it and run
`elab-tsaot2.exe`. [CHANGELOG.md](CHANGELOG.md) lists what changed.

If it crashes, the application can send a report to the developer. It asks
first, and sends no report without your agreement; see
[Crash reports](#crash-reports-sentry).

It also counts which of its views are opened. This is on unless you turn it
off; see [Usage statistics](#usage-statistics-posthog).

The package lists the third-party software it contains, with versions and
licenses, in `THIRD-PARTY-NOTICES.txt`, and as a software bill of materials
(CycloneDX) in `sbom.cdx.json`, which the release page also has
(`elab-tsaot2-vX.Y.Z-windows-x64.cdx.json`).

## Using it

The side pane on the left switches between views:

- **Powersystem**: build or edit the network (buses, branches, generators,
  loads) and its schematic.
- **SS Analysis**: solve the power flow with one of the steady-state engines
  (Renard, LAPACK, or Fengtian on the emulator).
- **Scenarios**: define scenarios as timed events, such as bus and branch
  faults, branch trips and generator events.
- **TD Analysis**: simulate scenarios in the time domain, plot the results,
  and check stability or critical clearing times. The software simulator
  needs no hardware; the emulator engine needs the board (see below).
- **Communication**, **Calibration**, **Mapper**, **Fitter** and
  **Auxiliary** are for the FPGA emulator; "Show hardware specific views"
  hides or shows them.

**Project** imports and exports each part as XML: the power system, its
schematic, the mapping onto the emulator, the scenario set and the calibration
values. **File > Load** opens a project file (`.etp`) that names the power
system, schematic, mapping and scenario set files and loads them together.
[`app/examples/`](app/examples/) has four projects to start from (5, 9, 18 and
59 buses, with fault scenarios; the 9-bus one is the WSCC benchmark); the
Windows package carries them in `examples/`. Power systems saved in the
application's first XML format (before October 2013) can be converted with
`scripts/convert-v1-powersystem.py`.

## Building

The application is C++20, built with CMake 3.19 or later, and needs:

- A C++20 compiler, GCC or Clang (with Qwt 6.1, GCC 14 or later; see below)
- Qt 5.15 or Qt 6, with the Widgets, Network, Xml and Svg modules
- Qwt built for the same Qt version: 6.1 or later for Qt 5, 6.2 or later
  for Qt 6
- Boost 1.70 or later (headers only)
- LAPACK and BLAS
- libxml2, to check imported XML files against their schemas

Build out of tree:

```
cmake -S app -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

It prefers Qt 6; pass `-DELABTSAOT2_QT_VERSION=5` for Qt 5. Libraries are
found in the default locations or through `CMAKE_PREFIX_PATH`, and
`-DQWT_PATH=...` points at a Qwt installed from source (with `include/` and
`lib/`). For settings you use every time, a `CMakeUserPresets.json` in
`app/` (not tracked by git) saves typing them.

### Linux (Debian/Ubuntu)

```
sudo apt install cmake ninja-build qtbase5-dev libqt5svg5-dev \
  libqt5opengl5-dev libqwt-qt5-dev libboost-dev \
  liblapack-dev libblas-dev libxml2-dev pkg-config
sudo apt install g++-14
cmake -S app -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DELABTSAOT2_QT_VERSION=5 \
  -DCMAKE_CXX_COMPILER=g++-14
cmake --build build
```

Ubuntu's Qwt for Qt 5 is version 6.1, whose headers do not compile as C++20
with GCC 13 (Ubuntu 24.04's default), hence GCC 14; CMake stops with a hint
if it finds that combination. Clang works too.

For Qt 6, install `qt6-base-dev`, `qt6-svg-dev` and `libqt6opengl6-dev`
instead of the Qt 5 packages. Ubuntu 24.04 has no Qwt built for Qt 6, so
build [Qwt](https://qwt.sourceforge.io/) 6.3 from source with Qt 6's `qmake`
and pass its install prefix as `-DQWT_PATH=...`; the Qt 6 Linux job in
[CI](.github/workflows/app.yml) shows the steps.

### Windows (MSYS2)

The original target. In an [MSYS2](https://www.msys2.org/) UCRT64 shell:

```
pacman -S --needed mingw-w64-ucrt-x86_64-{gcc,cmake,ninja,pkgconf,qt6-base,qt6-svg,qwt-qt6,boost,lapack,libxml2}
cmake -S app -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

[CI](.github/workflows/app.yml) runs these steps on every pull request that
touches the application, and on `master`: it builds the application, checks
that it starts and runs the tests. It does the same with Clang, in the CLANG64
environment; that is the build that is released, as only it can send
[crash reports](#crash-reports-sentry).

For Qt 5, install `qt5-base`, `qt5-svg` and `qwt-qt5` instead and add
`-DELABTSAOT2_QT_VERSION=5`. CI builds and tests with both Qt 5 and Qt 6, on
MSYS2 and on Ubuntu.

### Windows (MSVC)

The application also builds with Visual Studio's compiler, which CI checks
too. From a Developer Command Prompt for x64:

- Qt 6 for MSVC, from the Qt installer;
- Qwt 6.2 or later, built from source with that Qt's `qmake` and `nmake`,
  then `nmake install`; pass its install prefix as `-DQWT_PATH=...`;
- the other libraries from [vcpkg](https://vcpkg.io/):

```
vcpkg install --triplet x64-windows boost-any boost-bimap boost-bind boost-graph boost-mpl boost-property-map boost-ptr-container boost-random boost-smart-ptr boost-type-traits boost-ublas lapack libxml2
cmake -S app -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DQWT_PATH=C:/path/to/qwt ^
  -DCMAKE_TOOLCHAIN_FILE=%VCPKG_ROOT%/scripts/buildsystems/vcpkg.cmake
cmake --build build
```

To run it, put Qt's `bin`, Qwt's `lib` and vcpkg's `installed\x64-windows\bin`
on `PATH`. The MSVC job in [CI](.github/workflows/app.yml) shows every step.
The Windows package is still built with MSYS2.

The MSVC build can link CyUSB as well (see below): `-DELABTSAOT2_CYUSB=ON`
with a 64-bit `CyUSB.dll` built from `cyusb/`, which CI also checks.

### Emulator hardware (CyUSB)

The link to the FPGA-based emulator goes through the CyUSB wrapper in
[`cyusb/`](cyusb/). It is off by default, and the software engines work
without it. To enable it, build on Windows with `-DELABTSAOT2_CYUSB=ON`.

CyUSB is built from source, for the same architecture as the application:
build `CyUSB.dll` from `cyusb/` with MSVC (`cmake -A x64` for a 64-bit build,
as with MSYS2 UCRT64, or `-A Win32`; see [`cyusb/README.md`](cyusb/README.md))
and copy `CyUSB.dll` and `CyUSB.lib` into `cyusb/lib/`. Or put them in a
`lib/` folder next to a copy of `cyusb/include/`, and pass that folder as
`-DCYUSB_PATH=...`. Copy `CyUSB.dll` next to the executables. The Windows
package that CI builds is made this way and includes `CyUSB.dll`. The Cypress
USB driver must be installed for the emulator board to be found.

CI builds and packages only a 64-bit application. A 32-bit `CyUSB.dll` is
built by the `cyusb` workflow (its Win32 artifacts), but no CI job builds a
32-bit application that links it.

### Crash reports (Sentry)

The released Windows package can report its crashes to
[Sentry](https://sentry.io/), if the user agrees. Other builds cannot, unless
built for it. That needs Windows and MSYS2's CLANG64 environment, as the Sentry
SDK does not support MinGW's GCC. With the CLANG64 packages of the list above (`clang`, `lld` and `llvm-tools`
instead of `gcc`) and `unzip`:

```
scripts/build-sentry-sdk.sh sentry-sdk
cmake -S app -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DELABTSAOT2_SENTRY=ON -DCMAKE_PREFIX_PATH="$PWD/sentry-sdk"
cmake --build build
```

`-DELABTSAOT2_SENTRY_DSN=...` sets the Sentry project key. Only the Release
workflow sets this project's; without a key, the application does not ask for
crash reports and cannot send them.

No crash is recorded or sent unless the user agreed. The application asks when it starts, until it has an answer, and **Help > Crash
reports** changes the answer. After a no, nothing more is sent, and reports not
sent yet are deleted. Crash dumps are kept in
`%LOCALAPPDATA%\ELAB EPFL\elab-tsaot\crashes` until they are sent, for up to
2 days.

A crash dump contains parts of the application's memory. It also contains its
environment variables, so with crash reports on, the application first removes
those that it does not need, as they can hold passwords. Sentry also gets a
random number that identifies the installation and, like any server, the IP
address, from which it derives an approximate location.

To try it out, set `ELABTSAOT2_TEST_CRASH=1`: with crash reports on, the
application then crashes right after it starts. In a build without a key, turn
them on by setting the value `enabled` of the registry key
`HKEY_CURRENT_USER\Software\ELAB EPFL\elab-tsaot\crashReports` to `true`; the
crash dump stays on the computer.

### Usage statistics (PostHog)

The released Windows package counts, with [PostHog](https://posthog.com/) in
the European Union, when the application starts and which views are opened.
Each event has the date and time, the versions of the application and of the
operating system, and a random number that identifies the installation. No
files, names or data of yours are sent. PostHog sees the IP address, as any
server does.

It is on unless turned off. The application says so when it first starts, and
nothing is recorded or sent before that window is closed. **Help > Usage
statistics** changes the setting; turning it off deletes what was not sent
yet. Without a network, up to 1000 events wait in
`%LOCALAPPDATA%\ELAB EPFL\elab-tsaot\usage` and are sent later.

Other builds count nothing, unless configured with
`-DELABTSAOT2_POSTHOG_KEY=...`.

## Tests

`app/tests/` holds Qt Test tests for the application's core, one program per
area (`tst_powerflow`, `tst_io`, `tst_scenario`, `tst_simulator`,
`tst_examples`, `tst_auxiliary`): power flow with
both steady-state engines; saving and reopening a power system, schematic,
mapping and scenario set as XML; rejecting XML files that break the schema;
and the software time-domain simulator (steady state, a fault trajectory and
critical clearing times, for the classical and 1.1 generator models).
Most build their power systems in code; others load the example projects in
`app/examples/` and check that their power flow solves and that each scenario
stays stable or not, as its description says. The simulator's reference
values come from the current code: they catch changes in its results, they do
not prove the results right. The build above builds the tests too (turn them
off with `-DBUILD_TESTING=OFF`); run them with:

```
ctest --test-dir build --output-on-failure
```

To run them under AddressSanitizer and UndefinedBehaviorSanitizer (Linux or
macOS), configure with `-DELABTSAOT2_SANITIZE=ON`; see
[CONTRIBUTING.md](CONTRIBUTING.md#sanitizers).

## License

MIT ([LICENSE](LICENSE)). The third-party libraries and code it uses, and
their licenses, are in [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md).
