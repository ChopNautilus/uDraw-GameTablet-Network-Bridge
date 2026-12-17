# Release v1.3 - PS Vita tilt controls

This release adds working PS Vita accelerometer input to the uDraw GameTablet Network Bridge, with corrected orientation, smoothed movement, and a four-level speed selector in the Vita main menu.

## Installation
- Existing motion-enabled Pico firmware (v1.1 or later): install only the rebuilt Vita Sender VPK.
- Older Pico firmware: build and flash the included Pico firmware first, then install the Vita Sender VPK.
- Build commands and dependencies: see docs/BUILD.md.

## Compatibility
PC sender and existing pen/controller protocols are unchanged. USB HID descriptors and 27-byte report size are unchanged.

## Release assets
This ZIP contains source code and documentation, not compiled UF2/VPK binaries. Build with Pico SDK and VitaSDK.

## Test status
The user reported v1.3 works correctly on real PS Vita/Pico/PS3 hardware. This source archive has not been independently compiled or hardware-tested in this environment.
