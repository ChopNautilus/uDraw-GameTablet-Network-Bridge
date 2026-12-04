# Troubleshooting

## Pico setup network does not appear

- Confirm the firmware was built for a Wi-Fi-capable Pico board.
- Wait at least 15 seconds if previously saved Wi-Fi credentials are no longer valid.
- If persisted data must be removed completely, erase the Pico flash and flash the firmware again.

## Pico status remains offline/red

- Confirm sender and Pico are on the same LAN.
- Confirm the sender is using the Pico's current IPv4 address.
- Allow UDP port 31337 through the local firewall.
- Verify that another application is not intercepting or blocking UDP traffic.

## PC Sender controls work in the UI but not on the target

- First verify that Pico status is online.
- Confirm the Pico is connected by USB to the target host.
- Check keyboard mappings in the root README.

## Vita Sender cannot edit the IP

The current sender uses the native PS Vita IME in extended numeric mode so that IPv4 dots are available. Press Enter to validate and save the address.

## Wi-Fi changed

If the Pico cannot connect to its stored network for 15 seconds, it automatically returns to `uDraw-Pico-Setup`. Connect to that AP and open `http://192.168.4.1` to save new credentials.
