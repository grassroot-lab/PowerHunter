# Device Transmission Protocol 
import sys
from datetime import datetime
from UsbHid import UsbHid
import struct

REPORT_ID = 0x00   # 如果你的设备没有 Report ID，就用 0x00


class DevTP():
    def __init__(self, time_list, current_list, voltage_list):
        super().__init__()

        self.time_list = time_list
        self.current_list = current_list
        self.voltage_list = voltage_list
        # 启动 HID 线程
        self.dev = UsbHid()
        self.dev.data_received.connect(self.on_dev_receive)
        self.dev.start()

    def on_dev_receive(self, data):
        N = data[1]
        interval = data[2]

        #print("interval ", interval)

        year = int.from_bytes(data[3:5], byteorder='little')  # 2 bytes 小端
        month = data[5]
        day   = data[6]
        hour  = data[7]
        minute= data[8]
        second= data[9]
        ms    = int.from_bytes(data[10:12], byteorder='little')

        if year < 2000:   # 无效时间包
            print("Invalid timestamp, skip")
            return

        dt = datetime(year, month, day, hour, minute, second, ms*1000)

        t_ms = dt.timestamp() * 1000

        for num in range(N):
            # 使用有符号整数解析（'i'表示signed int，'f'表示float）
            current = struct.unpack('<f', data[(16 + num*8):(20 + num*8)])[0]
            current /= 1000
            voltage = struct.unpack('<f', data[(20 + num*8):(24 + num*8)])[0]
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

        # 打开失败则不再发送后续数据
        if not self.dev or not getattr(self.dev, "is_open", False):
            print("HID device is not open, abort send_open_packet.")
            return

        now = datetime.now()

        year = now.year              # 2025
        month = now.month            # 1-12
        day = now.day                # 1-31
        hour = now.hour              # 0-23
        minute = now.minute          # 0-59
        second = now.second          # 0-59
        ms = now.microsecond // 1000 # 0-999 取整除法

        # 时间格式： 年(2B) 月(1B) 日(1B) 时(1B) 分(1B) 秒(1B) 毫秒(2B)
        time_packet = (
            year.to_bytes(2, 'big') +
            bytes([month, day, hour, minute, second]) +
            ms.to_bytes(2, 'big')
        )

        # ★★★你要发送的数据包（任意内容，自己改）★★★
        payload = 'S'.encode('ascii') + time_packet

        # ★★★ Windows HID 发送格式 ★★★
        # 第一字节必须是 report_id（无 ID 时为 0x00）
        send_buf = bytes([REPORT_ID]) + payload

        # 如果不足 REPORT_SIZE，需要填充（大部分 HID 都要求填充）
        if len(send_buf) < self.dev.report_size:
            send_buf = send_buf + bytes(self.dev.report_size - len(send_buf))

        try:
            self.dev.send(send_buf)
            # QMessageBox.information(self, "发送成功", f"数据已发送：\n{send_buf.hex()}")
        except Exception as e:
            print("send message error!")
            # QMessageBox.critical(self, "发送失败", str(e))

    def send_close_packet(self):
        if not self.dev:
            # QMessageBox.warning(self, "警告", "设备未连接！")
            return
        
        self.dev.close()

        # ★★★你要发送的数据包（任意内容，自己改）★★★
        payload = 'E'.encode('ascii')

        # ★★★ Windows HID 发送格式 ★★★
        # 第一字节必须是 report_id（无 ID 时为 0x00）
        send_buf = bytes([REPORT_ID]) + payload

        # 如果不足 REPORT_SIZE，需要填充（大部分 HID 都要求填充）
        if len(send_buf) < self.dev.report_size:
            send_buf = send_buf + bytes(self.dev.report_size - len(send_buf))

        try:
            self.dev.send(send_buf)
            # QMessageBox.information(self, "发送成功", f"数据已发送：\n{send_buf.hex()}")
        except Exception as e:
            print("send message error!")

    def send_select_mode_packet(self, value):
        if not self.dev:
            # QMessageBox.warning(self, "警告", "设备未连接！")
            return

        print("select mode %d", value)
        # ★★★你要发送的数据包（任意内容，自己改）★★★
        payload = 'G'.encode('ascii') + value

        # ★★★ Windows HID 发送格式 ★★★
        # 第一字节必须是 report_id（无 ID 时为 0x00）
        send_buf = bytes([REPORT_ID]) + payload

        try:
            self.dev.send(send_buf)

            # QMessageBox.information(self, "发送成功", f"数据已发送：\n{send_buf.hex()}")
        except Exception as e:
            print("send message error!")


    def set_voltage(self, value):
        if (not self.dev) or (not getattr(self.dev, "is_open", False)):
            print("设备未连接，无法设置电压！")
            return
        
        value_int = int(value * 1000)  
        print("voltage %d", value_int)
        # ★★★你要发送的数据包（任意内容，自己改）★★★
        payload = 'H'.encode('ascii') + value_int.to_bytes(2, 'big')

        # ★★★ Windows HID 发送格式 ★★★
        # 第一字节必须是 report_id（无 ID 时为 0x00）
        send_buf = bytes([REPORT_ID]) + payload
        print(send_buf)
        try:
            self.dev.send(send_buf)
            # QMessageBox.information(self, "发送成功", f"数据已发送：\n{send_buf.hex()}")
        except Exception as e:
            print("send message error!")

    def set_sample_interval(self, value):
        if (not self.dev) or (not getattr(self.dev, "is_open", False)):
            print("设备未连接，无法设置采样间隔！")
            return

        # ★★★你要发送的数据包（任意内容，自己改）★★★
        payload = 'I'.encode('ascii') + bytes([value])
        send_buf = bytes([REPORT_ID]) + payload
        print(send_buf)
        try:
            self.dev.send(send_buf)
            # QMessageBox.information(self, "发送成功", f"数据已发送：\n{send_buf.hex()}")
        except Exception as e:
            print("send message error!")


    def close(self):
        if self.dev:
            self.dev.close()

