from PySide6.QtCore import QThread, Signal
import hid
import time

# Match PowerHunterDevice / Artery Custom HID descriptor
VID = 0x2E3C
PID = 0x5745

# Data channel: HID_REPORT_ID_6
# REPORT_COUNT = 0x3F = 63, Windows buffer = Report ID(1) + 63 = 64
REPORT_ID = 0xF0
DEFAULT_REPORT_LEN = 64


class UsbHid(QThread):
    data_received = Signal(bytes)

    def __init__(self):
        super().__init__()
        self.vid = VID
        self.pid = PID
        self.report_id = REPORT_ID
        self.report_out_size = DEFAULT_REPORT_LEN
        self.report_in_size = DEFAULT_REPORT_LEN
        self.report_size = DEFAULT_REPORT_LEN  # legacy alias: pad writes to OUT length
        self._running = True
        self.dev = None
        self.is_open = False

    def _apply_caps_from_enumerate(self):
        """Override default 64 with Windows Input/OutputReportByteLength if present."""
        for d in hid.enumerate():
            if d.get("vendor_id") != self.vid or d.get("product_id") != self.pid:
                continue
            in_len = d.get("input_report_length") or 0
            out_len = d.get("output_report_length") or 0
            if in_len:
                self.report_in_size = int(in_len)
            if out_len:
                self.report_out_size = int(out_len)
                self.report_size = self.report_out_size
            print(
                "HID caps:",
                f"product={d.get('product_string')!r}",
                f"usage_page={d.get('usage_page')}",
                f"usage={d.get('usage')}",
                f"input_report_length={in_len}",
                f"output_report_length={out_len}",
            )
            return

    def run(self):
        try:
            while self._running:
                if not self.dev or not self.is_open:
                    time.sleep(0.5)
                    continue
                data = self.dev.read(self.report_in_size)
                if data:
                    self.data_received.emit(bytes(data))
        except Exception as e:
            print("HID error:", e)

    def open(self):
        try:
            print(f"Trying HID open by VID/PID: {hex(self.vid)}:{hex(self.pid)}")
            self._apply_caps_from_enumerate()

            dev = hid.device()
            try:
                dev.open(self.vid, self.pid)
                print("HID open by VID/PID succeeded.")
            except Exception as e1:
                print("HID open by VID/PID failed:", repr(e1))
                dev = None

            if dev is None:
                print("Trying HID open via enumerate()/open_path() ...")
                for d in hid.enumerate():
                    if d.get("vendor_id") == self.vid and d.get("product_id") == self.pid:
                        try:
                            print("  matched device path:", d.get("path"))
                            dev = hid.device()
                            dev.open_path(d.get("path"))
                            print("HID open by path succeeded.")
                            break
                        except Exception as e2:
                            print("HID open_path failed for this item:", repr(e2))
                            dev = None

            if dev is None:
                raise OSError("HID open failed after trying VID/PID and open_path")

            self.dev = dev
            self.dev.set_nonblocking(True)
            self._running = True
            self.is_open = True
            print(
                "HID device opened.",
                f"write_len={self.report_out_size}",
                f"read_len={self.report_in_size}",
                f"report_id=0x{self.report_id:02X}",
            )

            if not self.isRunning():
                self.start()

        except Exception as e:
            print("HID open failed:", repr(e))
            try:
                print("Current hid.enumerate() list:")
                for d in hid.enumerate():
                    print(d)
            except Exception as ee:
                print("hid.enumerate() error:", repr(ee))
            self.dev = None
            self.is_open = False

    def send(self, data: bytes):
        if not self.dev or not self.is_open:
            print("HID send skipped: device not open")
            return

        output = bytes(data)
        if not output or output[0] != self.report_id:
            output = bytes([self.report_id]) + output

        if len(output) < self.report_out_size:
            output = output + bytes(self.report_out_size - len(output))
        else:
            output = output[: self.report_out_size]

        try:
            written = self.dev.write(output)
            if written != len(output):
                print(f"HID send warning: written {written} bytes, expected {len(output)}")
        except Exception as e:
            print("HID send failed:", repr(e), f"len={len(output)}")

    def close(self):
        self._running = False
        try:
            if self.isRunning():
                self.wait()
        except Exception:
            pass
        if self.dev is not None:
            try:
                self.dev.close()
            except Exception as e:
                print("HID close error:", repr(e))
        self.dev = None
        self.is_open = False
