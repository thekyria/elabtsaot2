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

## Building

The application is built with CMake 3.19 or later and needs:

- Qt 5.15 or Qt 6, with the Widgets, Xml and Svg modules
- Qwt built for the same Qt version: 6.1 or later for Qt 5, 6.2 or later
  for Qt 6
- Boost 1.70 or later (headers, plus the `timer` library)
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
  libqt5opengl5-dev libqwt-qt5-dev libboost-dev libboost-timer-dev \
  liblapack-dev libblas-dev libxml2-dev pkg-config
cmake -S app -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DELABTSAOT2_QT_VERSION=5
cmake --build build
```

### Windows (MSYS2)

The original target. In an [MSYS2](https://www.msys2.org/) UCRT64 shell:

```
pacman -S --needed mingw-w64-ucrt-x86_64-{gcc,cmake,ninja,pkgconf,qt6-base,qt6-svg,qwt-qt6,boost,lapack,libxml2}
cmake -S app -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

These are the steps the Windows job in [CI](.github/workflows/app.yml) runs
on every push that touches the application; it builds the application, checks
that it starts, runs the tests and packages it.

For Qt 5, install `qt5-base`, `qt5-svg` and `qwt-qt5` instead and add
`-DELABTSAOT2_QT_VERSION=5`. CI also builds and tests with Qt 5, on MSYS2 and
on Ubuntu.

### Emulator hardware (CyUSB)

The link to the FPGA-based emulator goes through the CyUSB wrapper in
[`cyusb/`](cyusb/). It is off by default, and the software engines work
without it. To enable it, build on Windows with `-DELABTSAOT2_CYUSB=ON`.

The prebuilt `cyusb/lib/CyUSB.dll` is 32-bit, so it only suits a 32-bit build.
For a 64-bit build, as with MSYS2 UCRT64, build a 64-bit `CyUSB.dll` from
`cyusb/` with MSVC (`cmake -A x64`, see [`cyusb/README.md`](cyusb/README.md)),
put `CyUSB.dll` and `CyUSB.lib` in a `lib/` folder next to a copy of
`cyusb/include/`, and pass that folder as `-DCYUSB_PATH=...`. Copy
`CyUSB.dll` next to the executables. The Windows package that CI builds is
made this way and includes `CyUSB.dll`. The Cypress USB driver must be
installed for the emulator board to be found.

## Tests

`app/tests/` holds Qt Test tests for the application's core: power flow with
both steady-state engines, saving and reopening a power system as XML, and
rejecting XML files that break the schema.
They build the power systems in code, so they need no data files. The build
above builds them too (turn them off with `-DBUILD_TESTING=OFF`); run them
with:

```
ctest --test-dir build --output-on-failure
```
