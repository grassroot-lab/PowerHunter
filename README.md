# PowerHunter

PowerHunter is a power measurement and visualization toolkit consisting of:

- **PowerHunter**: The overall project / toolchain.
- **PowerWatcher**: A PySide6 / pyqtgraph–based GUI application for real‑time voltage and current visualization.
- **PowerHunterDevice**: A USB HID hardware device used as the power measurement probe.

> Note: At the moment, the HID communication path is primarily designed for Windows HID.  
> On Linux, `hidapi` may fail to open some devices even when permissions are correct.

---

## Features

- **Real‑time plotting** of voltage and current using `pyqtgraph`.
- **Dual‑axis view**:
  - Left axis: Voltage (V)
  - Right axis: Current (mA)
- **Interactive timeline**:
  - Pause / resume scrolling.
  - Zoom in / zoom out with fixed time window.
  - Mouse hover tooltip with precise time / voltage / current values.
  - Drag to select a time range and show:
    - Average voltage
    - Average current
    - Estimated energy consumption (mWh)
- **Mode control for PowerHunterDevice**:
  - Power Output Mode
  - Series Connection Mode
- **Device control**:
  - Open / close measurement session.
  - Set output voltage.
  - Set sampling interval.


