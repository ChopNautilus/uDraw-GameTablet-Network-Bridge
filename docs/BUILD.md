# Build Guide

## Pico firmware

The current firmware targets **Raspberry Pi Pico 2 W** and uses Pico SDK **2.3.1** project metadata.

Typical command-line build with `PICO_SDK_PATH` configured:

```text
cmake -S firmware -B firmware/build
cmake --build firmware/build -j
```

Flash the resulting UF2 using the normal BOOTSEL workflow. A full flash erase/nuke is useful when intentionally clearing all persisted setup data.

## PC Sender

From `pc-sender/`:

```text
python main.py --host 192.168.1.100
```

Run protocol tests:

```text
python -m unittest discover -s tests -v
```

Create a standalone Windows executable:

```text
python -m pip install pyinstaller
python -m PyInstaller --onefile --windowed --name "uDraw-PC-Sender" --icon "udraw.ico" main.py
```

## Vita Sender

Install VitaSDK and ensure `VITASDK` points to the SDK root. From `vita-sender/`:

```text
cmake -S . -B build
cmake --build build
```

The CMake project creates `udraw-vita-sender.vpk` and packages the application icon, LiveArea assets and graphical help screen.

### Pico SDK 2.3.1 DHCP compatibility

The repository already contains the SDK 2.3.1-compatible DHCP implementation. It broadcasts DHCP replies directly to `255.255.255.255`; it must **not** use the non-existent `udp_set_flags(..., UDP_FLAGS_BROADCAST)` call.
