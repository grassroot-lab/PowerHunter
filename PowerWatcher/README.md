# PowerWatcher

PowerWatcher is the GUI component of the **PowerHunter** toolkit.  
It provides a PySide6 / pyqtgraph–based interface for real‑time visualization of voltage and current data acquired from **PowerHunterDevice**.

For full project overview and hardware notes, see the root [`README.md`](../README.md).

---

## Requirements

### Operating System

- Tested on **Linux (Ubuntu)**.  
  Windows is currently the primary target for HID communication with the existing device firmware.

### System Packages (Linux)

```bash
sudo apt update
sudo apt install libhidapi-dev libhidapi-hidraw0 libhidapi-libusb0
```

### Python & Dependencies

- Python 3.8+
- Recommended to use a virtual environment.

Required Python packages:

- `numpy`
- `PySide6`
- `pyqtgraph`
- `hidapi`

---

## Installation (from this subdirectory)

If you prefer to work from the `PowerWatcher` subfolder:

### 1. Clone the Repository

```bash
git clone https://github.com/grassroot-lab/PowerHunter.git
cd PowerHunter/PowerWatcher
```

### 2. Create and Activate Virtual Environment

```bash
python3 -m venv .venv
source .venv/bin/activate
```

### 3. Install Python Dependencies

```bash
pip install numpy PySide6 pyqtgraph hidapi
```

On Ubuntu, if `hidapi` build fails, ensure the system packages in the **Requirements** section are installed.

---

## Running PowerWatcher

With the virtual environment activated in `PowerWatcher/`:

```bash
python PowerWatcher.py
```

If everything is configured correctly and the **PowerHunterDevice** is connected, the **PowerWatcher** window will appear and start plotting live data once you press **Open**.

---

## HID Device Notes (PowerHunterDevice)

The device enumerates as a USB HID with:

- Vendor ID (VID): `0x0483`
- Product ID (PID): `0x5710`

On Linux, you may need appropriate udev rules to access `/dev/hidraw*` without `sudo`, for example:

```bash
sudo tee /etc/udev/rules.d/99-powerhunter-hid.rules >/dev/null <<'EOF'
SUBSYSTEM=="hidraw", ATTRS{idVendor}=="0483", ATTRS{idProduct}=="5710", MODE="0660", GROUP="plugdev"
EOF

sudo udevadm control --reload-rules
sudo udevadm trigger
```

Even with correct permissions, some Linux setups may still report `OSError('open failed')` when using `hidapi` with this particular device/firmware.  
In that case, running on **Windows** (or using a different USB communication backend such as `pyusb` with a compatible firmware) is recommended.

---

## Status

PowerWatcher is part of the PowerHunter project and is under active development.  
Contributions, suggestions, and issue reports are welcome.