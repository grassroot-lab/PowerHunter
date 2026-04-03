Linux Ubuntu
sudo apt update
sudo apt install libhidapi-dev libhidapi-hidraw0 libhidapi-libusb0

Install Python dependencies
python3 -m venv ~/PowerHunter/PowerWatcher/.venv
source ~/PowerHunter/PowerWatcher/.venv/bin/activate
pip install numpy PySide6 pyqtgraph hidapi

python PowerWatcher.py

---

## Project Structure

- `PowerWatcher.py`  
  Main GUI application (PowerWatcher). Creates the window, plots data, and handles user interaction.

- `DevTP.py`  
  Device Transmission Protocol layer.  
  Encodes / decodes packets between PowerWatcher and PowerHunterDevice, parses measurement frames, and pushes data into plotting buffers.

- `UsbHid.py`  
  Thin wrapper around `hidapi` (via Python `hid` module), running in a `QThread`.  
  Handles low‑level HID open / close / read / write operations.

- `HidTest.py`  
  Simple helper script to enumerate HID devices and print their information.

---

## Requirements

- **Operating System**
  - Tested on Linux (Ubuntu).  
    Windows is the primary target for HID communication with the current device firmware.


Installation
1. Clone the Repository
git clone https://github.com/grassroot-lab/PowerHunter.git
cd PowerHunter/PowerWatcher
2. Create and Activate Virtual Environment
python3 -m venv .venv
source .venv/bin/activate
3. Install Python Dependencies
pip install numpy PySide6 pyqtgraph hidapi
On Ubuntu, if hidapi build fails, make sure the system packages in the Requirements section are installed.

Running PowerWatcher
With the virtual environment activated in the project root:

python PowerWatcher.py
If everything is configured correctly and the PowerHunterDevice is connected, a window named PowerWatcher will appear and start plotting live data once you press Open.

HID Device Notes (PowerHunterDevice)
The device enumerates as a USB HID with:

Vendor ID (VID): 0x0483
Product ID (PID): 0x5710
On Linux, you may need appropriate udev rules to access /dev/hidraw* without sudo.
Example (for plugdev group):

sudo tee /etc/udev/rules.d/99-powerhunter-hid.rules >/dev/null <<'EOF'
SUBSYSTEM=="hidraw", ATTRS{idVendor}=="0483", ATTRS{idProduct}=="5710", MODE="0660", GROUP="plugdev"
EOF
sudo udevadm control --reload-rules
sudo udevadm trigger
Even with correct permissions, some Linux setups may still report OSError('open failed') when using hidapi with this particular device/firmware.
In that case, running on Windows (or using a different USB communication backend such as pyusb with a compatible firmware) is recommended.

Status
This project is under active development.
APIs, packet formats, and device behavior may change without notice.

Contributions, suggestions, and issue reports are welcome.