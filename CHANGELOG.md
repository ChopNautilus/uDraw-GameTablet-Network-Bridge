# Changelog

## v1.3 - PS Vita motion and tilt speed selector
- PS Vita accelerometer support using SceMotion and UDP motion packets.
- Pico maps received X/Y/Z motion to uDraw HID report bytes 19-24.
- Corrected X/Y orientation for normal PS Vita use.
- Added 80/20 motion smoothing.
- Added main-menu tilt speed levels 1-4, all slower than the v1.2 experiment.
- Preserved pen, controller, PC sender, Wi-Fi setup and USB descriptors.

### Verification
User confirmed the motion and orientation worked on a PS3, and subsequently reported v1.3 working well. No independent compilation or hardware testing was performed for this packaged source.
