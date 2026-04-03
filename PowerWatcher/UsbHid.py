from PySide6.QtCore import QThread, Signal
import hid
import time

# ★★★ 换成你的 HID 设备信息 ★★★
VID = 0x0483       # 你的设备 VID
PID = 0x5710       # 你的设备 PID

REPORT_SIZE = 64    # 根据你的 report size 修改
ENDPOINT_IN = 0x81  # 通常为设备定义的入口

class UsbHid(QThread):
    data_received = Signal(bytes)

    def __init__(self):
        super().__init__()
        self.vid = VID
        self.pid = PID
        self.report_size = REPORT_SIZE
        self._running = True
        self.dev = None
        self.is_open = False

    def run(self):
        try:
            while self._running:
                if not self.dev or not self.is_open:
                    time.sleep(0.5)
                    continue
                data = self.dev.read(ENDPOINT_IN, self.report_size)
                if data:
                    self.data_received.emit(bytes(data))
                #time.sleep(0.01)
        except Exception as e:
            print("HID error:", e)

    def open(self):
        try:
            print(f"Trying HID open by VID/PID: {hex(self.vid)}:{hex(self.pid)}")

            # 优先尝试按 VID/PID 打开
            dev = hid.device()
            try:
                dev.open(self.vid, self.pid)
                print("HID open by VID/PID succeeded.")
            except Exception as e1:
                print("HID open by VID/PID failed:", repr(e1))
                dev = None

            # 如果失败，尝试通过 enumerate 得到 path，再用 open_path()
            if dev is None:
                print("Trying HID open via enumerate()/open_path() ...")
                for d in hid.enumerate():
                    print("  enumerate item:", d)
                    if d.get("vendor_id") == self.vid and d.get("product_id") == self.pid:
                        try:
                            path = d.get("path")
                            print("  matched device path:", path)
                            dev = hid.device()
                            dev.open_path(path)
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

            print("HID device fully opened and configured.")

            # 启动读取数据的线程（只在未启动时启动一次）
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

        # 如果设备没有 Report ID，需要在前面加 0x00
        # 根据你的设备决定是否加
        output = data

        try:
            written = self.dev.write(output)
            if written != len(output):
                print(f"HID send warning: written {written} bytes, expected {len(output)}")
        except Exception as e:
            print("HID send failed:", repr(e))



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
