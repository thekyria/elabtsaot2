# elabtsaot2
The v2 of Elab-TSAOT, a Power System Transient Stability Analysis &amp; Optimization Tool written in C++

## Layout

- [`app/`](app/): the application (Qt, qmake)
- [`cyusb/`](cyusb/): the CyUSB wrapper DLL that talks to the FPGA emulator
  over USB (MSVC, CMake)
- [`third_party/cypress-cyapi/`](third_party/cypress-cyapi/): Cypress's CyAPI,
  which `cyusb/` builds on (under Cypress's own license)

Each part has its own CI workflow in `.github/workflows/`: `app.yml` and
`cyusb.yml`. `pre-commit.yml` and `gitleaks.yml` check the whole repository.
See [CONTRIBUTING.md](CONTRIBUTING.md) for how to run the checks locally.

## Building

The application is built with qmake and needs:

- Qt 5.15 or Qt 6, with the Widgets, Xml and Svg modules
- Qwt built for the same Qt version: 6.1 or later for Qt 5, 6.2 or later
  for Qt 6
- Boost (headers, plus the `timer` library)
- LAPACK and BLAS
- libxml2, found through pkg-config, to check imported XML files against
  their schemas

Build out of tree:

```
mkdir build && cd build
qmake ../app/elab-tsaot2.pro
make
```

Libraries are looked up in the compiler's default locations. To point at
other locations, create `app/elabtsaot2local.pri` (it is not tracked by git)
and set any of `QWT_PATH`, `BOOST_PATH`, `LAPACK_PATH`, `LIBXML2_PATH` or
`BOOST_LIB_SUFFIX` (for example `-mt`), as described in
`app/elabtsaot2config.pri`.

### CMake

`app/CMakeLists.txt` builds the same application and tests with CMake 3.19
or later. It sits beside the qmake files for now, and CI builds both.

```
cmake -S app -B build-cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build-cmake
ctest --test-dir build-cmake
```

It prefers Qt 6; pass `-DELABTSAOT2_QT_VERSION=5` for Qt 5. Libraries are
found in the default locations or through `CMAKE_PREFIX_PATH`, and
`-DQWT_PATH=...` points at a Qwt installed from source. On Windows,
`-DELABTSAOT2_CYUSB=ON -DCYUSB_PATH=...` links CyUSB, as `CONFIG+=cyusb`
does with qmake. On MSYS2, also install `cmake` and `ninja` and add
`-G Ninja`.

### Linux (Debian/Ubuntu)

```
sudo apt install qtbase5-dev libqt5svg5-dev libqt5opengl5-dev \
  libqwt-qt5-dev libboost-dev libboost-timer-dev liblapack-dev libblas-dev \
  libxml2-dev pkg-config
```

### Windows (MSYS2)

The original target. In an [MSYS2](https://www.msys2.org/) UCRT64 shell:

```
pacman -S --needed mingw-w64-ucrt-x86_64-{gcc,make,pkgconf,qt6-base,qt6-svg,qwt-qt6,boost,lapack,libxml2}
mkdir build && cd build
qmake6 ../app/elab-tsaot2.pro CONFIG+=release CONFIG-=debug_and_release BOOST_LIB_SUFFIX=-mt
mingw32-make
```

MSYS2 names the Boost libraries with a `-mt` tag, hence `BOOST_LIB_SUFFIX`.
These are the steps the Windows job in [CI](.github/workflows/app.yml) runs
on every push that touches the application; it builds the application, checks
that it starts and packages it.

For Qt 5, install `qt5-base`, `qt5-svg` and `qwt-qt5` instead and run
`qmake-qt5`. CI also builds and tests with Qt 5, on MSYS2 and on Ubuntu.

### Emulator hardware (CyUSB)

The link to the FPGA-based emulator goes through the CyUSB wrapper in
[`cyusb/`](cyusb/). It is off by default, and the software engines work
without it. To enable it, build on Windows with `qmake CONFIG+=cyusb`.

The prebuilt `cyusb/lib/CyUSB.dll` is 32-bit, so it only suits a 32-bit build.
For a 64-bit build, as with MSYS2 UCRT64, build a 64-bit `CyUSB.dll` from
`cyusb/` with MSVC (`cmake -A x64`, see [`cyusb/README.md`](cyusb/README.md)),
put `CyUSB.dll` and `CyUSB.lib` in a `lib/` folder next to a copy of
`cyusb/include/`, and pass that folder as `CYUSB_PATH`. The Windows package
that CI builds is made this way and includes `CyUSB.dll`. The Cypress USB
driver must be installed for the emulator board to be found.

## Tests

`app/tests/` holds Qt Test tests for the application's core: power flow with
both steady-state engines, saving and reopening a power system as XML, and
rejecting XML files that break the schema.
They build the power systems in code, so they need no data files. Build and
run them out of tree, with the same options as the application:

```
mkdir build-tests && cd build-tests
qmake ../app/tests/tests.pro
make
make check
```

On Windows with MSYS2, run `tst_core.exe` from the build folder instead of
`make check`, which fails there. Both CI jobs run the tests.
