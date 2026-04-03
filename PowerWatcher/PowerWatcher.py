import sys
import numpy as np
from PySide6.QtWidgets import QApplication, QWidget, QVBoxLayout, QHBoxLayout, QTextEdit, QPushButton, QMessageBox, QSlider, QLabel
from PySide6.QtCore import Qt
from PySide6.QtCore import QTimer
from PySide6.QtGui import QMouseEvent
import pyqtgraph as pg
from DevTP import DevTP
from datetime import datetime
import struct


class MainWindow(QWidget):
    def __init__(self):
        super().__init__()

        self.setWindowTitle("Power Watcher")

        layout = QVBoxLayout()

        # Open Button
        open_close_layout = QHBoxLayout()
        self.open_btn = QPushButton("Open")
        open_close_layout.addWidget(self.open_btn)
        self.open_btn.clicked.connect(self.on_open_btn)

        # Close Button
        self.close_btn = QPushButton("Close")
        open_close_layout.addWidget(self.close_btn)
        self.close_btn.clicked.connect(self.on_close_btn)
        layout.addLayout(open_close_layout)

        # Pause/Resume Button
        self.pause_btn = QPushButton("Pause")
        layout.addWidget(self.pause_btn)
        self.pause_btn.clicked.connect(self.on_pause_btn)
        self.is_paused = False

        # Zoom buttons (horizontal layout)
        zoom_layout = QHBoxLayout()
        self.zoom_in_btn = QPushButton("Zoom In")
        self.zoom_out_btn = QPushButton("Zoom Out")
        zoom_layout.addWidget(self.zoom_in_btn)
        zoom_layout.addWidget(self.zoom_out_btn)
        layout.addLayout(zoom_layout)
        self.zoom_in_btn.clicked.connect(self.on_zoom_in)
        self.zoom_out_btn.clicked.connect(self.on_zoom_out)
        
        # Time window size in milliseconds (default 5 seconds)
        self.time_window_ms = 5000
        # 保存暂停前的X轴范围，用于恢复时保持zoom大小
        self.paused_x_range = None
        
        # 拖动选择相关变量
        self.is_dragging = False
        self.drag_start_pos = None
        self.drag_start_time = None
        self.selection_region = None  # 用于显示选择区域的LinearRegionItem

        # Mode Select Button
        mode_layout = QHBoxLayout()
        self.power_output_mode_btn = QPushButton("Power Output Mode")
        mode_layout.addWidget(self.power_output_mode_btn)
        self.power_output_mode_btn.clicked.connect(self.on_power_output_mode_btn)

        self.series_connection_btn = QPushButton("Series Connection Mode")
        mode_layout.addWidget(self.series_connection_btn)
        self.series_connection_btn.clicked.connect(self.on_series_connection_mode_btn)
        layout.addLayout(mode_layout)

        self.label = QLabel("Voltage: 0.00 V")
        layout.addWidget(self.label)

        self.slider = QSlider(Qt.Horizontal)
        # 设置滑块范围（0 ~ 5V，步长50mV）
        self.slider.setMinimum(20)
        self.slider.setMaximum(80)  # 5V / 0.05V = 100
        self.slider.setValue(0)
        self.slider.setTickInterval(1)
        self.slider.setSingleStep(1)
        self.slider.setTickPosition(QSlider.TickPosition.TicksBelow)

        # 信号连接
        self.slider.valueChanged.connect(self.on_setting_voltage)

        layout.addWidget(self.slider)


        self.sampleIntervalLabel = QLabel("Sample Interval: 0 ms")
        layout.addWidget(self.sampleIntervalLabel)

        self.sampleIntervalSlider = QSlider(Qt.Horizontal)
        # 设置滑块范围（0 ~ 5V，步长50mV）
        self.sampleIntervalSlider.setMinimum(1)    # 1ms
        self.sampleIntervalSlider.setMaximum(100)  # 100ms
        self.sampleIntervalSlider.setValue(1)
        self.sampleIntervalSlider.setTickInterval(1)
        self.sampleIntervalSlider.setSingleStep(1)
        self.sampleIntervalSlider.setTickPosition(QSlider.TickPosition.TicksBelow)

        # 信号连接
        self.sampleIntervalSlider.valueChanged.connect(self.on_setting_sample_interval)

        layout.addWidget(self.sampleIntervalSlider)


        self.time_list = []     # 存放时间戳（数值型）
        self.voltage_list = []   # 电压
        self.current_list = []   # 电流

        self.DevTP = DevTP(self.time_list, self.current_list, self.voltage_list)

        # 创建图表
        self.plot_widget = pg.PlotWidget()
        self.plot_widget.setBackground("w")
        self.plot_widget.showGrid(x=True, y=True)
        
        # 启用鼠标交互：允许缩放和平移
        self.plot_widget.setMouseEnabled(x=True, y=True)  # 允许X和Y轴缩放
        self.plot_widget.showButtons()  # 显示缩放/平移按钮

        # 主曲线，左轴 (Voltage)
        self.plot_widget.setLabel('left', 'Voltage', units='V')
        # 禁用自动SI单位前缀，固定显示V
        self.plot_widget.getAxis('left').enableAutoSIPrefix(False)
        # 允许显示负电压，初始范围0V到10V
        self.plot_widget.setYRange(0, 10)
        # 设置电压轴的范围限制，防止缩放超出范围
        self.plot_widget.getViewBox().setLimits(yMin=0, yMax=85)
        self.voltage_curve = self.plot_widget.plot(pen='b', name="Voltage")

        # 右轴：电流
        self.plot_widget.showAxis('right')
        self.plot_widget.setLabel('right', 'Current', units='mA')
        # 禁用自动SI单位前缀，固定显示mA
        self.plot_widget.getAxis('right').enableAutoSIPrefix(False)

        self.current_view = pg.ViewBox()
        self.plot_widget.scene().addItem(self.current_view)
        self.plot_widget.getAxis('right').linkToView(self.current_view)
        self.current_view.setXLink(self.plot_widget)
        # 电流曲线绑定到右侧 ViewBox
        self.current_curve = pg.PlotDataItem(pen='r', name="Current")
        self.current_view.addItem(self.current_curve)

        # 允许显示负电流，初始范围-250mA到250mA
        self.current_view.setYRange(-250, 250)
        # 设置电流轴的范围限制，防止缩放超出范围
        self.current_view.setLimits(yMin=-1000, yMax=1000)

        # 保持右轴和主轴同步
        self.plot_widget.getViewBox().sigResized.connect(self.updateViews)

        # 创建鼠标悬停提示框
        self.tooltip = pg.TextItem(
            anchor=(0, 0), 
            border='k',  # 黑色边框
            fill=(255, 255, 240, 230),  # 浅黄色背景，半透明
            color='k'  # 黑色文字
        )
        self.tooltip.setZValue(1000)  # 确保提示框在最上层
        self.plot_widget.addItem(self.tooltip)
        self.tooltip.hide()  # 初始隐藏

        # 连接鼠标移动信号
        self.plot_widget.scene().sigMouseMoved.connect(self.on_mouse_moved)
        
        # 创建选择区域（LinearRegionItem用于显示拖动选择的时间范围）
        self.selection_region = pg.LinearRegionItem(
            values=[0, 0],
            brush=(100, 150, 255, 50),  # 半透明蓝色
            pen=(100, 150, 255, 200),   # 蓝色边框
            movable=False,              # 不允许拖动边界
            bounds=None
        )
        self.selection_region.setZValue(10)
        self.selection_region.hide()  # 初始隐藏
        self.plot_widget.addItem(self.selection_region)
        
        # 安装事件过滤器以检测鼠标按下和释放
        self.plot_widget.installEventFilter(self)

        layout.addWidget(self.plot_widget)
        self.setLayout(layout)

        # 定时器模拟实时数据
        self.timer = QTimer()
        self.timer.timeout.connect(self.update_plot)
        
    def eventFilter(self, obj, event):
        """事件过滤器，用于检测鼠标按下和释放"""
        if obj == self.plot_widget and isinstance(event, QMouseEvent):
            if event.type() == QMouseEvent.Type.MouseButtonPress:
                if event.button() == Qt.LeftButton and self.is_paused:
                    # 鼠标按下，开始拖动选择
                    viewbox = self.plot_widget.getViewBox()
                    scene_pos = self.plot_widget.mapToScene(event.pos())
                    if viewbox.sceneBoundingRect().contains(scene_pos):
                        mouse_point = viewbox.mapSceneToView(scene_pos)
                        mouse_x = mouse_point.x()
                        self.is_dragging = True
                        self.drag_start_pos = scene_pos
                        self.drag_start_time = mouse_x
                        # 显示选择区域
                        self.selection_region.setRegion([mouse_x, mouse_x])
                        self.selection_region.show()
                        # 禁用plot_widget的鼠标交互，防止拖动时平移视图
                        self.plot_widget.setMouseEnabled(x=False, y=False)
                        return True  # 阻止默认的鼠标事件处理
            
            elif event.type() == QMouseEvent.Type.MouseButtonRelease:
                if event.button() == Qt.LeftButton and self.is_dragging:
                    # 鼠标释放，结束拖动
                    self.is_dragging = False
                    # 恢复plot_widget的鼠标交互
                    self.plot_widget.setMouseEnabled(x=True, y=True)
                    # 保持选择区域和统计信息显示
                    return True  # 阻止默认的鼠标事件处理
        
        return super().eventFilter(obj, event)
    
    def updateViews(self):
            self.current_view.setGeometry(self.plot_widget.getViewBox().sceneBoundingRect())
            self.current_view.linkedViewChanged(self.plot_widget.getViewBox(), self.current_view.XAxis)

    def on_mouse_moved(self, pos):
        """处理鼠标移动事件，显示数据点信息（仅在暂停状态下显示）"""
        # 只有在暂停状态下才显示提示框
        if not self.is_paused:
            self.tooltip.hide()
            if self.is_dragging:
                self.is_dragging = False
                self.selection_region.hide()
            return
        
        if len(self.time_list) == 0:
            self.tooltip.hide()
            if self.is_dragging:
                self.is_dragging = False
                self.selection_region.hide()
            return
        
        # 将场景坐标转换为视图坐标（数据坐标）
        viewbox = self.plot_widget.getViewBox()
        
        # 如果正在拖动，更新选择区域
        if self.is_dragging and viewbox.sceneBoundingRect().contains(pos):
            mouse_point = viewbox.mapSceneToView(pos)
            mouse_x = mouse_point.x()
            
            # 更新选择区域
            start_time = min(self.drag_start_time, mouse_x)
            end_time = max(self.drag_start_time, mouse_x)
            self.selection_region.setRegion([start_time, end_time])
            
            # 计算选择范围内的统计信息
            self.update_selection_statistics(start_time, end_time, mouse_point)
            return
        
        # 正常悬停显示
        if viewbox.sceneBoundingRect().contains(pos):
            # 转换为数据坐标
            mouse_point = viewbox.mapSceneToView(pos)
            mouse_x = mouse_point.x()
            mouse_y = mouse_point.y()
            
            # 找到最近的数据点（根据X坐标，即时间）
            if len(self.time_list) > 0:
                # 使用numpy找到最近的索引
                time_array = np.array(self.time_list)
                idx = np.argmin(np.abs(time_array - mouse_x))
                
                # 获取该点的数据
                time_val = self.time_list[idx]
                voltage_val = self.voltage_list[idx]
                current_val = self.current_list[idx]
                
                # 格式化时间（从毫秒时间戳转换为可读格式）
                try:
                    time_str = datetime.fromtimestamp(time_val / 1000.0).strftime('%H:%M:%S.%f')[:-3]
                except (ValueError, OSError):
                    # 如果时间戳无效，直接显示数值
                    time_str = f"{time_val:.0f} ms"
                
                # 更新提示框文本
                tooltip_text = f"时间: {time_str}\n电压: {voltage_val:.2f} V\n电流: {current_val:.4f} mA"
                self.tooltip.setText(tooltip_text)
                
                # 设置提示框位置（在鼠标位置附近，使用鼠标的Y坐标）
                # 稍微偏移，避免遮挡鼠标
                offset_x = (viewbox.viewRange()[0][1] - viewbox.viewRange()[0][0]) * 0.02
                self.tooltip.setPos(mouse_x + offset_x, mouse_y)
                self.tooltip.show()
            else:
                self.tooltip.hide()
        else:
            self.tooltip.hide()
    
    def update_selection_statistics(self, start_time, end_time, mouse_point):
        """计算选择范围内的统计信息并更新提示框"""
        if len(self.time_list) == 0:
            return
        
        # 找到选择范围内的数据点索引
        time_array = np.array(self.time_list)
        # 找到在范围内的索引
        mask = (time_array >= start_time) & (time_array <= end_time)
        indices = np.where(mask)[0]
        
        if len(indices) == 0:
            # 如果没有数据点，隐藏提示框
            self.tooltip.hide()
            return
        
        # 计算平均值和耗电量
        selected_voltages = [self.voltage_list[i] for i in indices]
        selected_currents = [self.current_list[i] for i in indices]
        selected_times = [self.time_list[i] for i in indices]
        
        avg_voltage = np.mean(selected_voltages)
        avg_current = np.mean(selected_currents)
        
        # 计算耗电量：对每个时间段积分
        # 能量 = Σ(电压(V) * 电流(A) * 时间间隔(s))
        # 电流单位是mA，需要转换为A
        total_energy_joules = 0.0
        if len(selected_times) > 1:
            # 计算每个时间段的能量并累加
            for i in range(len(selected_times) - 1):
                dt = (selected_times[i + 1] - selected_times[i]) / 1000.0  # 时间间隔（秒）
                # 使用当前点和下一个点的平均值作为该时间段的功率
                v_avg = (selected_voltages[i] + selected_voltages[i + 1]) / 2.0
                i_avg = (selected_currents[i] + selected_currents[i + 1]) / 2.0
                # 功率 = V * I，能量 = 功率 * 时间
                power_watts = v_avg * (i_avg / 1000.0)  # 转换为瓦特
                total_energy_joules += power_watts * dt
        elif len(selected_times) == 1:
            # 只有一个数据点，使用平均值估算
            time_span_seconds = (end_time - start_time) / 1000.0
            total_energy_joules = avg_voltage * (avg_current / 1000.0) * time_span_seconds
        
        # 转换为毫瓦时（mWh）：1 J = 1 W·s = (1/3600) Wh = (1000/3600) mWh
        # 所以：能量(mWh) = 能量(J) / 3.6
        energy_mwh = total_energy_joules / 3.6  # 转换为毫瓦时
        
        # 格式化时间范围
        try:
            start_time_str = datetime.fromtimestamp(start_time / 1000.0).strftime('%H:%M:%S.%f')[:-3]
            end_time_str = datetime.fromtimestamp(end_time / 1000.0).strftime('%H:%M:%S.%f')[:-3]
        except (ValueError, OSError):
            start_time_str = f"{start_time:.0f} ms"
            end_time_str = f"{end_time:.0f} ms"
        
        # 更新提示框文本
        tooltip_text = (
            f"时间范围: {start_time_str} ~ {end_time_str}\n"
            f"平均电压: {avg_voltage:.2f} V\n"
            f"平均电流: {avg_current:.4f} mA\n"
            f"耗电量: {energy_mwh:.6f} mWh"
        )
        self.tooltip.setText(tooltip_text)
        
        # 设置提示框位置（在鼠标位置附近）
        viewbox = self.plot_widget.getViewBox()
        offset_x = (viewbox.viewRange()[0][1] - viewbox.viewRange()[0][0]) * 0.02
        self.tooltip.setPos(end_time + offset_x, mouse_point.y())
        self.tooltip.show()



    # 绘图刷新：每50ms或100ms执行
    def update_plot(self):
        if len(self.time_list) == 0:
            return  # 空数据直接跳过
        self.voltage_curve.setData(self.time_list, self.voltage_list)
        self.current_curve.setData(self.time_list, self.current_list)

        # 只有在未暂停时才自动滚动到最新数据
        if not self.is_paused:
            self.plot_widget.setXRange(self.time_list[-1] - self.time_window_ms, self.time_list[-1])

    def on_setting_voltage(self, value):
        voltage = value * 0.05  # 转换回伏特
        
        # 这里可以调用你的设备控制函数设置电压
        self.DevTP.set_voltage(voltage)

        self.label.setText(f"Voltage: {voltage:.2f} V")

    def on_setting_sample_interval(self, value):
        sample_interval = value * 1  # 转换回毫秒
        self.DevTP.set_sample_interval(sample_interval)
        self.sampleIntervalLabel.setText(f"Sample Interval: {sample_interval} ms")

    def on_open_btn(self):
        self.time_list.clear()
        self.current_list.clear()
        self.voltage_list.clear()
        self.DevTP.send_open_packet()
        self.timer.start(100)   # 100ms刷新

    def on_close_btn(self):
        self.DevTP.send_close_packet()
        self.timer.stop()
        self.time_list.clear()
        self.current_list.clear()
        self.voltage_list.clear()
        self.is_paused = False
        self.pause_btn.setText("Pause")

    def on_pause_btn(self):
        """暂停/继续按钮处理"""
        self.is_paused = not self.is_paused
        if self.is_paused:
            self.pause_btn.setText("Resume")
            # 暂停时，保存当前的X轴范围（zoom大小），不改变视图
            viewbox = self.plot_widget.getViewBox()
            x_range = viewbox.viewRange()[0]  # 获取当前X轴范围 [min, max]
            self.paused_x_range = x_range
            # 根据当前范围计算time_window_ms，用于恢复时保持相同的zoom
            if x_range[1] > x_range[0]:
                self.time_window_ms = x_range[1] - x_range[0]
        else:
            self.pause_btn.setText("Pause")
            # 继续时，隐藏提示框和选择区域，恢复自动滚动到最新数据，使用保存的time_window_ms保持zoom大小
            self.tooltip.hide()
            self.selection_region.hide()
            self.is_dragging = False
            # 确保恢复鼠标交互
            self.plot_widget.setMouseEnabled(x=True, y=True)
            if len(self.time_list) > 0:
                self.plot_widget.setXRange(self.time_list[-1] - self.time_window_ms, self.time_list[-1])

    def on_power_output_mode_btn(self):
        self.DevTP.send_select_mode_packet(b'\x01')

    def on_series_connection_mode_btn(self):
        self.DevTP.send_select_mode_packet(b'\x00')

    def on_zoom_in(self):
        """缩小时间窗口，显示更短时间的数据"""
        self.time_window_ms = max(1000, self.time_window_ms * 0.7)  # 最小1秒
        # 如果未暂停，立即更新视图
        if not self.is_paused and len(self.time_list) > 0:
            self.plot_widget.setXRange(self.time_list[-1] - self.time_window_ms, self.time_list[-1])

    def on_zoom_out(self):
        """放大时间窗口，显示更长时间的数据"""
        self.time_window_ms = min(86400000, self.time_window_ms * 1.5)  # 最大24hours
        # 如果未暂停，立即更新视图
        if not self.is_paused and len(self.time_list) > 0:
            self.plot_widget.setXRange(self.time_list[-1] - self.time_window_ms, self.time_list[-1])

    def closeEvent(self, event):
        if self.DevTP:
            self.DevTP.close()
        event.accept()

app = QApplication(sys.argv)
widget = MainWindow()
widget.resize(800, 800)
widget.show()
app.exec()
