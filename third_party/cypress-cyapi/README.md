# Cypress CyAPI

CyAPI is Cypress Semiconductor's C++ library for talking to EZ-USB devices
through the Cypress USB driver. It comes from the EZ-USB development kit and
is kept here unchanged, under Cypress's own license terms, not the
repository's [LICENSE](../../LICENSE).

- `include/`: the headers (`CyAPI.h` and the files it includes)
- `lib/x86`, `lib/x64`: the static `CyAPI.lib` for MSVC, 32- and 64-bit
- `lib/BC6`: a build for Borland C++ Builder; not used here
- `docs/`: the CyAPI reference (`CyAPI.chm`, `CyAPI.pdf`)
- `examples/`: Cypress's sample projects

It is used only by [`cyusb/`](../../cyusb/), whose `CMakeLists.txt` links
`lib/<arch>/CyAPI.lib`.
