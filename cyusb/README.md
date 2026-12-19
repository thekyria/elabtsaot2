# cyusb
An API-wrapper to the Cypress CY7C68016 USB2.0 controller


## Third-party files

The following come from Cypress Semiconductor's CyAPI (part of the EZ-USB
development kit) and remain under Cypress's own license terms, not the MIT
license of this repository:

- `inc/cyapi/`
- `lib/cyapi/`
- `etc/cyapi/` (documentation and sample projects)

The rest of `cyusb/` (`inc/cyusb.h`, `src/`, `test/` and the `CyUSB*`
binaries in `lib/`) is covered by the repository's [LICENSE](../LICENSE).

## Building

Windows only, with MSVC (Visual Studio 2015 or later) and CMake 3.15+.
It links the prebuilt Cypress `CyAPI.lib` from `lib/cyapi/`. Run from this
`cyusb/` folder:

```bat
cmake -S . -B build -A Win32
cmake --build build --config Release
```

Use `-A x64` for a 64-bit build. The output goes to `build/bin/`:
`CyUSB.dll` (`CyUSBd.dll` for Debug) and `cyusb_test.exe`, an interactive test
that needs a connected device and the Cypress USB driver.

elabtsaot2 itself links the prebuilt 32-bit `lib/CyUSB.dll`. To use a DLL
built from these sources, build with `-A Win32` and copy `CyUSB.dll` and
`CyUSB.lib` (or the `d` Debug variants) into `lib/`.
