# Device Transmission Protocol
# Match current Artery Custom HID:
#   Data channel Report ID = 0xF0
#   REPORT_COUNT = 63 -> Windows transfer length = 64
#   Ignore Report IDs 0x02/0x03/0x04/0x05 (LED / button)
from datetime import datetime
from UsbHid import UsbHid, REPORT_ID
import struct


class DevTP():
    def __init__(self, time_list, current_list, voltage_list):
        super().__init__()

        self.time_list = time_list
        self.current_list = current_list
        self.voltage_list = voltage_list
        self.dev = UsbHid()
        self.dev.data_received.connect(self.on_dev_receive)
        self.dev.start()

    def _out_size(self) -> int:
        return getattr(self.dev, "report_out_size", 64) or 64

    def _build_out(self, payload: bytes) -> bytes:
        """[0xF0] + command, padded to OutputReportByteLength (usually 64)."""
        send_buf = bytes([REPORT_ID]) + payload
        out_size = self._out_size()
        if len(send_buf) < out_size:
            send_buf = send_buf + bytes(out_size - len(send_buf))
        else:
            send_buf = send_buf[:out_size]
        return send_buf

    def on_dev_receive(self, data):
        if not data or len(data) < 2:
            return

        # Windows read usually includes Report ID; only parse data channel 0xF0
        if data[0] == REPORT_ID:
            data = data[1:]
        elif data[0] != ord("p"):
            return

        # Upload packet: 'p' + N + interval + time(9) + reserved + samples[8]
        # Samples start at offset 16
        if len(data) < 16 or data[0] != ord("p"):
            return

        N = data[1]
        interval = data[2]
        max_n = (len(data) - 16) // 8
        if N == 0 or N > max_n:
            return

        year = int.from_bytes(data[3:5], byteorder="little")
        month = data[5]
        day = data[6]
        hour = data[7]
        minute = data[8]
        second = data[9]
        ms = int.from_bytes(data[10:12], byteorder="little")

        if not (2000 <= year <= 2100 and 1 <= month <= 12 and 1 <= day <= 31
                and hour <= 23 and minute <= 59 and second <= 59 and ms <= 999):
            print("Invalid timestamp, skip")
            return

        dt = datetime(year, month, day, hour, minute, second, ms * 1000)
        t_ms = dt.timestamp() * 1000

        for num in range(N):
            current = struct.unpack("<f", data[(16 + num * 8):(20 + num * 8)])[0]
            current /= 1000
            voltage = struct.unpack("<f", data[(20 + num * 8):(24 + num * 8)])[0]
            voltage /= 1000
            self.add_data(t_ms, current, voltage)
            t_ms += interval

    def add_data(self, t, i, v):
        self.time_list.append(t)
        self.current_list.append(i)
        self.voltage_list.append(v)

    def send_open_packet(self):
        if not self.dev:
            print("NO Device")
            return

        self.dev.open()
        if not self.dev or not getattr(self.dev, "is_open", False):
            print("HID device is not open, abort send_open_packet.")
            return

        now = datetime.now()
        time_packet = (
            now.year.to_bytes(2, "big") +
            bytes([now.month, now.day, now.hour, now.minute, now.second]) +
            (now.microsecond // 1000).to_bytes(2, "big")
        )
        try:
            self.dev.send(self._build_out(b"S" + time_packet))
        except Exception:
            print("send message error!")

    def send_close_packet(self):
        if not self.dev:
            return
        try:
            if getattr(self.dev, "is_open", False):
                self.dev.send(self._build_out(b"E"))
        except Exception:
            print("send message error!")
        self.dev.close()

    def send_select_mode_packet(self, value):
        if not self.dev:
            return
        print("select mode %d", value)
        payload = b"G" + (bytes([value]) if isinstance(value, int) else bytes(value))
        try:
            self.dev.send(self._build_out(payload))
        except Exception:
            print("send message error!")

    def set_voltage(self, value):
        if (not self.dev) or (not getattr(self.dev, "is_open", False)):
            print("Device not connected, cannot set voltage!")
            return
        value_int = int(value * 1000)
        print("voltage %d", value_int)
        send_buf = self._build_out(b"H" + value_int.to_bytes(2, "big"))
        print(send_buf[:16].hex(), "...", f"len={len(send_buf)}")
        try:
            self.dev.send(send_buf)
        except Exception:
            print("send message error!")

    def set_sample_interval(self, value):
        if (not self.dev) or (not getattr(self.dev, "is_open", False)):
            print("Device not connected, cannot set sample interval!")
            return
        send_buf = self._build_out(b"I" + bytes([value]))
        print(send_buf[:8].hex(), "...", f"len={len(send_buf)}")
        try:
            self.dev.send(send_buf)
        except Exception:
            print("send message error!")

    def close(self):
        if self.dev:
            self.dev.close()
