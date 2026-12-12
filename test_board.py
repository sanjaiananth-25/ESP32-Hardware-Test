from getpass import getpass
from pathlib import Path
import re
import subprocess
import sys
import time

import serial
from serial.tools import list_ports

root = Path(__file__).resolve().parent
if len(sys.argv) == 1:
    for number in (1, 2, 3):
        log = root / f"board-{number}-wifi-result.log"
        if log.exists() and log.read_text().startswith("Wi-Fi PASS | MAC "):
            print(f"Board {number} previously verified: {log.read_text().strip()}", flush=True)
            continue
        if number > 1:
            input(f"Connect only board {number}, then press Enter here. ")
        subprocess.run([sys.executable, "-u", __file__, str(number)], check=True)
    print("All three boards passed their individual Wi-Fi tests.")
    sys.exit(0)
board = int(sys.argv[1])
ports = list(list_ports.comports())
if len(ports) != 1 or ports[0].vid != 0x10C4 or ports[0].pid != 0xEA60:
    sys.exit("Connect just one ESP32 with the CP210x USB bridge and run the task again.")
port = ports[0].device
print(f"Board {board} on {port}. Step 1: read the chip MAC to identify the board.", flush=True)
esptool = Path.home() / ".platformio/packages/tool-esptool/esptool.exe"
pio = Path(sys.executable).with_name("platformio.exe")

def read_mac():
    result = subprocess.run([esptool, "--port", port, "read-mac"], capture_output=True, text=True)
    print(result.stdout, result.stderr, flush=True)
    match = re.search(r"MAC:\s*([\da-f]{2}(?::[\da-f]{2}){5})", result.stdout, re.I)
    return match[1] if result.returncode == 0 and match else None

mac = read_mac()
if not mac:
    input("Hold BOOT, press Enter here, and release BOOT when the MAC appears. ")
    mac = read_mac()
if not mac:
    sys.exit("Chip did not respond. Check the cable and BOOT button.")
for previous in range(1, board):
    log = root / f"board-{previous}-wifi-result.log"
    if log.exists() and mac.lower() in log.read_text().lower():
        sys.exit(f"This MAC already belongs to board {previous}. Swap boards and rerun.")
print(f"Step 2: uploading the test sketch to {mac}.", flush=True)
upload = [pio, "run", "--project-dir", root, "-t", "upload", "--upload-port", port]
if subprocess.call(upload):
    input("Hold BOOT and press Enter here. Release BOOT when Writing appears. ")
    subprocess.run(upload, check=True)
print("Step 3: reading messages from the board at 115200 baud.", flush=True)
with serial.Serial(port, 115200, timeout=1) as device:
    device.dtr = False
    device.rts = True
    time.sleep(0.25)
    device.rts = False
    deadline = time.monotonic() + 45
    while time.monotonic() < deadline:
        line = device.readline().decode(errors="replace").strip()
        if not line:
            continue
        print(line, flush=True)
        if line.startswith("Enter your 2.4 GHz"):
            network = input("2.4 GHz Wi-Fi name: ")
            device.write(network.encode() + b"\n")
        elif line.startswith("Enter the Wi-Fi password"):
            device.write(getpass("Wi-Fi password (hidden): ").encode() + b"\n")
            deadline = time.monotonic() + 40
        elif line.startswith("Wi-Fi PASS"):
            if mac.lower() not in line.lower():
                sys.exit("MAC differs from the chip check. Result not recorded.")
            (root / f"board-{board}-wifi-result.log").write_text(line + "\n")
            print(f"Board {board} passed. The IP is its address on your Wi-Fi.")
            break
        elif line.startswith("Wi-Fi timeout"):
            sys.exit("The board did not receive an IP address.")
    else:
        sys.exit("Timed out waiting for the board.")

