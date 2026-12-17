# PS Vita accelerometer bridge (v1.3)

## Transport
VitaSDK `sceMotionStartSampling` / `sceMotionGetState` reads acceleration X/Y/Z. Vita Sender transmits an eight-byte UDP datagram to the existing Pico endpoint on port 31337: ASCII `AM` (2 bytes) then X, Y, Z as unsigned 16-bit little-endian integers (6 bytes).

## Mapping
Normal handheld orientation uses (-X,-Y,+Z). A first-order low-pass filter applies `filtered = 0.8 * previous + 0.2 * current`. The output is `clamp(round(512 + filtered * scale), 0, 1023)` with scale selected in the menu:

| Speed | Scale (units/g) | Relative to v1.2 scale 64 |
|---|---:|---:|
| 1 | 8 | 87.5% less |
| 2 | 16 | 75% less |
| 3 | 24 | 62.5% less |
| 4 | 32 | 50% less |

Pico copies values to HID offsets 19-24 (X/Y/Z, little-endian). Offsets 25-26 stay at `00 02`. If motion packets stop for over 500 ms, the Pico sends neutral `0x0200` for each axis. The USB HID report stays 27 bytes.

## Usage
On the Vita main menu highlight TILT SPEED and press Left/Right, or Cross to cycle. Then choose CONNECT. Return to the menu with Start+Select to try another level. Speed resets to 1 when restarting the app. The Pico firmware from motion-enabled v1.1 is compatible and needs no reflash for this update.

## Notes
The mapping is experimental and based on game testing rather than a physical uDraw accelerometer calibration. The sensitivity values affect the HID motion signal, not the game's actual ball velocity, which also depends on game physics.
