# cyusb
An API-wrapper to the Cypress CY7C68016 USB2.0 controller


## Third-party files

The wrapper builds on Cypress Semiconductor's CyAPI, kept in
[`../third_party/cypress-cyapi/`](../third_party/cypress-cyapi/) under
Cypress's own license terms. Everything in `cyusb/` (`include/cyusb.h`,
`src/`, `test/` and the `CyUSB*` binaries in `lib/`) is covered by the
repository's [LICENSE](../LICENSE).

## Building

Windows only, with MSVC (Visual Studio 2015 or later) and CMake 3.15+.
It links the prebuilt Cypress `CyAPI.lib` from
`../third_party/cypress-cyapi/lib/`. Run from this
`cyusb/` folder:

```bat
cmake -S . -B build -A Win32
cmake --build build --config Release
```

Use `-A x64` for a 64-bit build. The output goes to `build/bin/<config>/`:
`CyUSB.dll` (`CyUSBd.dll` for Debug) and `cyusb_test.exe`, an interactive test
that needs a connected device and the Cypress USB driver. Add
`-DCYUSB_WARNINGS_AS_ERRORS=ON` to fail on compiler warnings, as CI does.

An elabtsaot2 build with `-DELABTSAOT2_CYUSB=ON` links `CyUSB.lib` from
`lib/` by default: build with `-A Win32` or `-A x64`, the same architecture as
the application, and copy `CyUSB.dll` and `CyUSB.lib` (or the `d` Debug
variants) into `lib/`. No prebuilt binaries are kept in the repository. The
64-bit Windows package that CI builds uses a `-A x64` build; see the
top-level README.

## Version

The library's version is the `project()` version in `CMakeLists.txt`,
separate from the application's. The DLL reports it through `CyUSBVersion()`,
and elabtsaot2 shows it in "Help > About".

## CI

`.github/workflows/cyusb.yml` runs on pull requests, and on `master`, when
`cyusb/` or `third_party/cypress-cyapi/` changes:

- MSVC builds for Win32 and x64, Release and Debug, with warnings as errors.
  The built DLLs and `.lib` files are attached to each run as artifacts; the
  Win32 Release ones suit a 32-bit elabtsaot2 build (copy them into `lib/`).
  `cyusb_test` is built but not run, since it needs hardware.
- A MinGW compile check (compile only; MinGW can't link `CyAPI.lib`).
- cppcheck and clang-tidy (configured in the repository's top-level
  [`.clang-tidy`](../.clang-tidy), shared with `app/`).
- A complexity check (lizard): no function above a cyclomatic complexity of
  15. An HTML report of every function is attached to each run.
- An EditorConfig check.
- A check that no build artifacts are committed outside `lib/`.
