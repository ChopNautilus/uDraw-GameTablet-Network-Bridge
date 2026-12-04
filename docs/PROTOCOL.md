# Network Protocol

All runtime control traffic uses UDP port **31337**.

## Pen packet

The pen message is exactly 16 bytes:

| Offset | Size | Description |
| --- | --- | --- |
| 0 | 2 | ASCII magic `UD` |
| 2 | 1 | Protocol major: `1` |
| 3 | 1 | Protocol minor: `1` |
| 4 | 2 | Big-endian sequence number |
| 6 | 1 | Flags: bit 0 surface, bit 1 pen present, bit 2 tip down |
| 7 | 1 | Reserved/buttons |
| 8 | 2 | Big-endian X, range 0-1919 |
| 10 | 2 | Big-endian Y, range 0-1079 |
| 12 | 1 | Pressure |
| 13 | 1 | Reserved |
| 14 | 2 | CRC-16/CCITT over bytes 0-13 |

## Controller packet

Controller messages are exactly five bytes:

`K Y buttons0 buttons1 dpad`

The low nibble of `dpad` uses the HID hat-switch convention. `0x0F` is neutral.

## Availability probe

- Request: ASCII `UDPING01`
- Response: ASCII `UDPONG01`
- Both are exactly eight bytes.
- The Pico replies to the originating IP address and UDP source port.

## Diagnostics

The firmware broadcasts textual diagnostic messages on UDP **31338**. Diagnostic traffic is not required by either sender.
