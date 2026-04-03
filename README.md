# PowerHunter

PowerHunter is a power measurement and visualization toolkit consisting of:

- **PowerHunter**: The overall project / toolchain.
- **PowerWatcher**: A PySide6 / pyqtgraph–based GUI application for real‑time voltage and current visualization.
- **PowerHunterDevice**: A USB HID hardware device used as the power measurement probe.

> Note: At the moment, the HID communication path is primarily designed for Windows HID.  
> On Linux, `hidapi` may fail to open some devices even when permissions are correct.

---

## Components

- **PowerWatcher** (GUI): real‑time visualization of voltage and current, device control, and interactive analysis.  
  See [`PowerWatcher/README.md`](PowerWatcher/README.md) for detailed usage, installation, and HID notes.
- **PowerHunterDevice** (hardware): USB HID measurement probe streaming voltage/current samples to the host.

---

## Quick Start

### 1. Clone the Repository

```bash
git clone https://github.com/grassroot-lab/PowerHunter.git
cd PowerHunter
```

### 2. Run the GUI (PowerWatcher)

The recommended way is to follow the instructions in [`PowerWatcher/README.md`](PowerWatcher/README.md), which cover:

- Creating a virtual environment
- Installing Python dependencies
- Platform‑specific notes for HID access
- How to start the **PowerWatcher** application

---

## Status

This project is under active development.  
APIs, packet formats, and device behavior may change without notice.

Contributions, suggestions, and issue reports are welcome.
