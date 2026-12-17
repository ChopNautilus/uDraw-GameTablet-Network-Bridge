# uDraw GameTablet Network Bridge

An open-source project that brings a THQ uDraw GameTablet for PlayStation 3 back to life by using a Raspberry Pi Pico 2 W as a USB HID receiver and either a Windows PC or a PlayStation Vita as the network input device.

The project has three independent components:

- **Pico receiver firmware** - emulates the original uDraw USB HID device and receives pen/controller state over Wi-Fi.
- **PC Sender** - Windows/Python sender with mouse input, keyboard mappings, a visual controller and live Pico availability detection.
- **Vita Sender** - PS Vita homebrew sender using front/rear touch and Vita controls as uDraw input.

## Architecture

```text
PC Sender -------------------- UDP 31337 -------------------+
                                                             |
PS Vita Sender -------------- UDP 31337 -------------------+--> Pico 2 W --> USB --> PS3 / host
                           PING UDPING01 <----> UDPONG01
```

Normal uDraw input and availability probes share UDP port **31337**. Diagnostic broadcasts use UDP **31338**.

## Repository layout

- `firmware/` - Raspberry Pi Pico 2 W firmware, first-run Wi-Fi setup portal and HID implementation.
- `pc-sender/` - PC sender source and protocol tests.
- `vita-sender/` - PS Vita sender source, LiveArea assets and help screen.
- `docs/` - protocol and setup documentation.

## Pico first-run setup

On first boot, or when saved Wi-Fi cannot be reached within 15 seconds, the Pico creates:

- SSID: `uDraw-Pico-Setup`
- WPA2 password: `udrawsetup`
- Setup page: `http://192.168.4.1`

Enter the 2.4 GHz Wi-Fi SSID and password used by the sender devices. Credentials are stored in Pico flash with CRC32 validation.

## PC Sender

Requirements:

- Python 3.10 or newer recommended.
- Tkinter, normally included with the standard Windows Python installer.

Run:

```text
python main.py --host 192.168.1.100
```

The UDP port is fixed at **31337**.

Keyboard mapping:

| Key | uDraw control |
| --- | --- |
| `1` | Cross |
| `2` | Triangle |
| `3` | Circle |
| `4` | Square |
| `5` | Start |
| `6` | Select |
| `7` | PS |
| Arrow keys | D-pad, including diagonals |

To create a Windows executable:

```text
python -m pip install pyinstaller
python -m PyInstaller --onefile --windowed --name "uDraw-PC-Sender" --icon "udraw.ico" main.py
```

## PS Vita Sender

Build with VitaSDK. The application provides:

- editable Pico IPv4 address using the native Vita IME;
- front touch for pen/cursor movement;
- L or R + front touch for pen press;
- upper-left or upper-right rear touch + front touch for stronger pressure;
- Vita buttons and D-pad mapped to uDraw controls;
- L + R mapped to the PS button;
- live green/red Pico status using PING/PONG;
- graphical help screen and LiveArea assets.

## PING/PONG

Senders transmit the eight-byte ASCII packet `UDPING01`. The Pico answers directly to the sender with `UDPONG01`. This check is separate from the pen and controller packet streams.

## Privacy and publication

The repository is intended to contain no private SSIDs, Wi-Fi passwords, personal paths, email addresses, API keys or account tokens. Wi-Fi credentials are entered by the owner at first boot and remain on the Pico.

## Acknowledgements

This project benefited from prior open-source work and technical research by **TheOfficialFloW / VitaShell**, **Brandon Wilson (`brandonlw`) / uDrawTablet**, and **RPCS3**. See [ACKNOWLEDGEMENTS.md](ACKNOWLEDGEMENTS.md) for details, links, attribution and licensing notes.

## Legal notice

This is an independent compatibility project. THQ, uDraw, PlayStation, PS3 and PS Vita are trademarks of their respective owners. This project is not affiliated with or endorsed by THQ, Sony Interactive Entertainment or Raspberry Pi Ltd.

## License

Project-authored source code and documentation in this repository are released under the MIT License, except for third-party files that retain their own license headers and terms. See `THIRD_PARTY.md`.


### v1.3: PS Vita motion support

The PS Vita sender now streams its accelerometer over Wi-Fi to the Pico 2 W. The Pico places X/Y/Z values into bytes 19-24 of the existing 27-byte uDraw HID input report; byte positions 25-26 remain unchanged. No USB descriptor changes are required. The PC sender remains unchanged.

In the Vita main menu select **TILT SPEED: < 1 >** with Left/Right (or Cross to cycle) before choosing CONNECT. Levels 1-4 use 8, 16, 24, and 32 HID units per g respectively; all are slower than the earlier experimental v1.2 setting of 64. X and Y are inverted to match normal handheld orientation and motion is smoothed using an 80/20 low-pass filter. The setting lasts until the app exits.

For a new installation build and flash the Pico firmware from this source and install the Vita Sender VPK. If you already have the working motion-enabled v1.1 Pico firmware, only update the Vita VPK. See docs/MOTION.md and CHANGELOG.md.
