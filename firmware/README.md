# uDraw Pico HID V17.1 - First Access Web Setup + Ping/Pong

Publication-clean Pico 2 W receiver. No personal SSID, password, path, email, token or secret is included.

## First boot
1. Flash the UF2 and restart the Pico.
2. Join Wi-Fi `uDraw-Pico-Setup` using password `udrawsetup`.
3. Open `http://192.168.4.1`.
4. Enter the 2.4 GHz SSID and password, then press **Save and restart**.
5. The credentials are stored in the final flash sector with CRC32 validation. They are not transmitted anywhere except to the Pico setup page.

If saved Wi-Fi cannot be reached within 15 seconds, the Pico returns to setup AP mode automatically.

## Runtime
- uDraw pen + controller + PING/PONG: UDP 31337
- Diagnostics: UDP 31338
- Ping `UDPING01`, pong `UDPONG01`
- Old synthetic square/sweep test code remains removed.

## Security note
The setup AP uses WPA2 with the public initial password `udrawsetup`. Configure the Pico in a trusted location and do not leave it powered indefinitely in setup mode.

### Pico SDK 2.3.1 compatibility fix
The DHCP server sends offers/ACKs directly to `255.255.255.255`. No non-existent `UDP_FLAGS_BROADCAST`/`udp_set_flags()` API is used; this matches the lwIP integration used by current Raspberry Pi Pico SDK examples.
