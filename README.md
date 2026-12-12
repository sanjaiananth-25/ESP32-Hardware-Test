# ESP32 hardware testing in VS Code

USB-only bring-up for ESP32 development boards using PlatformIO and the Arduino framework. Three boards were tested individually. Each joined a 2.4 GHz Wi-Fi network and received an IP address.

## Run a board check

1. Open this folder in VS Code with PlatformIO installed. Connect one ESP32 by USB.
2. Build and upload the `esp32dev` environment. Open the serial monitor at 115200 baud and reset the board.
3. After the Wi-Fi scan, enter the network name and password locally, each followed by Enter. The firmware reports `Wi-Fi PASS` after association and address assignment. A 30-second timeout allows another attempt.

The two-second heartbeat reports uptime while the asynchronous scan runs. The Windows VS Code test task additionally uses Python, pyserial and PlatformIO’s esptool to check CP210x-connected boards individually. Close other serial monitors before using it. Local pass logs contain hardware and network identifiers and are excluded from version control.
