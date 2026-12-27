# CyUSB binaries

An elabtsaot2 build with `-DELABTSAOT2_CYUSB=ON` links `CyUSB.lib` (and
`CyUSBd.lib` for Debug, if there) from this folder, unless `CYUSB_PATH` points
elsewhere. Nothing is kept here: build `CyUSB.dll` from `cyusb/` with MSVC
(see [`../README.md`](../README.md)) for the same architecture as the
application, and copy `CyUSB.dll` and `CyUSB.lib` here. Git ignores them.
