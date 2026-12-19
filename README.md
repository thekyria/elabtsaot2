# elabtsaot2
The v2 of Elab-TSAOT, a Power System Transient Stability Analysis &amp; Optimization Tool written in C++

## Building

The application is built with qmake and needs:

- Qt 5 with the Widgets, Xml, XmlPatterns and Svg modules (not Qt 6, which
  dropped XmlPatterns)
- Qwt 6.1 or later, built for Qt 5
- Boost (headers, plus the `timer` library)
- LAPACK and BLAS

Build out of tree:

```
mkdir build && cd build
qmake ../elab-tsaot2.pro
make
```

Libraries are looked up in the compiler's default locations. To point at
other locations, create `elabtsaot2local.pri` next to `elab-tsaot2.pro` (it is
not tracked by git) and set any of `QWT_PATH`, `BOOST_PATH`, `LAPACK_PATH` or
`BOOST_LIB_SUFFIX` (for example `-mt`), as described in
`elabtsaot2config.pri`.

### Linux (Debian/Ubuntu)

```
sudo apt install qtbase5-dev libqt5xmlpatterns5-dev libqt5svg5-dev \
  libqwt-qt5-dev libboost-dev libboost-timer-dev liblapack-dev libblas-dev
```

### Windows

The original target. The intended route is MSYS2 with its MinGW-w64 Qt 5,
Qwt, Boost and LAPACK packages; this has not been tested yet.

### Emulator hardware (CyUSB)

The link to the FPGA-based emulator goes through the CyUSB wrapper in
[`cyusb/`](cyusb/). It is off by default, and the software engines work
without it. To enable it, build on Windows with `qmake CONFIG+=cyusb`. The
prebuilt `cyusb/lib/CyUSB.dll` is 32-bit, so this also needs a 32-bit build.
