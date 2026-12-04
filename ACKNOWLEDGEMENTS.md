# Acknowledgements and Research References

This project was built through hardware protocol investigation, emulator behavior comparison, and PS Vita homebrew development. The following projects were especially useful references and deserve explicit credit.

## VitaShell - TheOfficialFloW

[VitaShell](https://github.com/TheOfficialFloW/VitaShell) was an important reference for the PS Vita sender, especially for native IME dialog handling and general Vita homebrew application behavior.

VitaShell is developed by TheOfficialFloW and contributors and is licensed under GPL-3.0. No VitaShell source code is redistributed as part of this project; VitaShell was used as an implementation reference while developing the Vita sender.

## uDrawTablet - Brandon Wilson / brandonlw

[Brandon Wilson's uDrawTablet](https://github.com/brandonlw/uDrawTablet) and the historical [uDraw PC project page](https://brandonw.net/udraw/) were valuable references for understanding the PS3 uDraw GameTablet, its controls, and earlier PC-side approaches to using the tablet. The historical project page identifies uDrawTablet 8.0.0 as the latest published driver/application version.

No uDrawTablet source code or binaries are redistributed in this repository. Credit remains with Brandon Wilson (`brandonlw`) and the original project contributors.

## RPCS3

[RPCS3](https://github.com/RPCS3/rpcs3) was a key technical reference for the PS3-facing side of the project. Its uDraw GameTablet emulation, including `GameTablet.cpp`, helped provide a known software implementation against which USB descriptors and expected device behavior could be compared.

RPCS3 is a free and open-source PlayStation 3 emulator/debugger and is licensed under GPL-2.0. No RPCS3 source code or binaries are redistributed in this project.

## Raspberry Pi Pico SDK and TinyUSB

The Pico firmware is built on the Raspberry Pi Pico SDK, lwIP and TinyUSB. Their upstream licenses and notices remain applicable. The included `pico_sdk_import.cmake` retains its original Raspberry Pi license notice.

## VitaSDK and vita2d

The PS Vita sender depends on VitaSDK and vita2d for compilation and runtime APIs. They are external dependencies and are not bundled as prebuilt libraries in this repository.

## Thank you

Thanks to the authors and contributors of these projects for publishing their work. Their documentation, source code and prior hardware research made it significantly easier to understand the original uDraw ecosystem and build a modern network bridge around it.

This repository is an independent compatibility project and is not affiliated with or endorsed by TheOfficialFloW, Brandon Wilson, RPCS3, THQ, Sony Interactive Entertainment, or Raspberry Pi Ltd.
