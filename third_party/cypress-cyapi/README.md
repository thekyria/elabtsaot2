# Cypress CyAPI

CyAPI is Cypress Semiconductor's C++ library for talking to EZ-USB devices
through the Cypress USB driver. It comes from the EZ-USB development kit and
is kept here under Cypress's own license terms, not the repository's
[LICENSE](../../LICENSE). Only what the build uses is kept, unchanged:

- `include/`: the headers (`CyAPI.h` and the files it includes)
- `lib/x86`, `lib/x64`: the static `CyAPI.lib` for MSVC, 32- and 64-bit

The rest of the kit (the CyAPI Programmer's Reference, Cypress's sample
projects and a Borland C++ Builder library) is not kept; it comes with the
kit.

It is used only by [`cyusb/`](../../cyusb/), whose `CMakeLists.txt` links
`lib/<arch>/CyAPI.lib`.
