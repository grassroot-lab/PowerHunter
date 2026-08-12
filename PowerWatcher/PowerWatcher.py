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
        # Saved X-axis range while paused, to restore the same zoom
        self.paused_x_range = None

        # Drag-to-select state
        self.is_dragging = False
        self.drag_start_pos = None
        self.drag_start_time = None
        self.selection_region = None  # LinearRegionItem for selection range

        # Mode Select Button
        mode_layout = QHBoxLayout()
        self.power_output_mode_btn = QPushButton("Power Output Mode")
        mode_layout.addWidget(self.power_output_mode_btn)
        self.power_output_mode_btn.clicked.connect(self.on_power_output_mode_btn)

        self.series_connection_btn = QPushButton("Series Connection Mode")
        mode_layout.addWidget(self.series_connection_btn)
        self.series_connection_btn.clicked.connect(self.on_series_connection_mode_btn)
        layout.addLayout(mode_layout)

        self.label = QLabel("Voltage: 3.00 V")
        layout.addWidget(self.label)

        self.slider = QSlider(Qt.Horizontal)
        # TPS7A47: 1.4 V ~ 20.5 V, step 100 mV
        self.slider.setMinimum(14)     # 1.4 V
        self.slider.setMaximum(205)    # 20.5 V
        self.slider.setValue(30)       # default 3.0 V, matches firmware
        self.slider.setTickInterval(1)
        self.slider.setSingleStep(1)
        self.slider.setTickPosition(QSlider.TickPosition.TicksBelow)

        # Signal connection
        self.slider.valueChanged.connect(self.on_setting_voltage)

        layout.addWidget(self.slider)

        self.sampleIntervalLabel = QLabel("Sample Interval: 0 ms")
        layout.addWidget(self.sampleIntervalLabel)

        self.sampleIntervalSlider = QSlider(Qt.Horizontal)
        # Sample interval range: 1 ms ~ 100 ms
        self.sampleIntervalSlider.setMinimum(1)    # 1 ms
        self.sampleIntervalSlider.setMaximum(100)  # 100 ms
        self.sampleIntervalSlider.setValue(1)
        self.sampleIntervalSlider.setTickInterval(1)
        self.sampleIntervalSlider.setSingleStep(1)
        self.sampleIntervalSlider.setTickPosition(QSlider.TickPosition.TicksBelow)

        # Signal connection
        self.sampleIntervalSlider.valueChanged.connect(self.on_setting_sample_interval)

        layout.addWidget(self.sampleIntervalSlider)

        self.time_list = []      # timestamps (numeric, ms)
        self.voltage_list = []   # voltage
        self.current_list = []   # current

        self.DevTP = DevTP(self.time_list, self.current_list, self.voltage_list)

        # Create plot
        self.plot_widget = pg.PlotWidget()
        self.plot_widget.setBackground("w")
        self.plot_widget.showGrid(x=True, y=True)

        # Enable mouse interaction: zoom and pan
        self.plot_widget.setMouseEnabled(x=True, y=True)
        self.plot_widget.showButtons()

        # Main curve, left axis (Voltage)
        self.plot_widget.setLabel('left', 'Voltage', units='V')
        # Disable auto SI prefix, always show V
        self.plot_widget.getAxis('left').enableAutoSIPrefix(False)
        # Allow negative voltage display; initial range 0 V to 10 V
        self.plot_widget.setYRange(0, 10)
        # Voltage axis limits to avoid over-zooming
        self.plot_widget.getViewBox().setLimits(yMin=0, yMax=85)
        self.voltage_curve = self.plot_widget.plot(pen='b', name="Voltage")

        # Right axis: Current
        self.plot_widget.showAxis('right')
        self.plot_widget.setLabel('right', 'Current', units='mA')
        # Disable auto SI prefix, always show mA
        self.plot_widget.getAxis('right').enableAutoSIPrefix(False)

        self.current_view = pg.ViewBox()
        self.plot_widget.scene().addItem(self.current_view)
        self.plot_widget.getAxis('right').linkToView(self.current_view)
        self.current_view.setXLink(self.plot_widget)
        # Bind current curve to right ViewBox
        self.current_curve = pg.PlotDataItem(pen='r', name="Current")
        self.current_view.addItem(self.current_curve)

        # Allow negative current; initial range -250 mA to 250 mA
        self.current_view.setYRange(-250, 250)
        # Current axis limits to avoid over-zooming
        self.current_view.setLimits(yMin=-1000, yMax=1000)

        # Keep right axis synced with main axis
        self.plot_widget.getViewBox().sigResized.connect(self.updateViews)

        # Mouse hover tooltip
        self.tooltip = pg.TextItem(
            anchor=(0, 0),
            border='k',  # black border
            fill=(255, 255, 240, 230),  # light yellow, semi-transparent
            color='k'  # black text
        )
        self.tooltip.setZValue(1000)  # keep tooltip on top
        self.plot_widget.addItem(self.tooltip)
        self.tooltip.hide()  # hidden initially

        # Mouse move signal
        self.plot_widget.scene().sigMouseMoved.connect(self.on_mouse_moved)

        # Selection region (LinearRegionItem for drag-selected time range)
        self.selection_region = pg.LinearRegionItem(
            values=[0, 0],
            brush=(100, 150, 255, 50),  # semi-transparent blue
            pen=(100, 150, 255, 200),   # blue border
            movable=False,              # do not allow dragging edges
            bounds=None
        )
        self.selection_region.setZValue(10)
        self.selection_region.hide()  # hidden initially
        self.plot_widget.addItem(self.selection_region)

        # Event filter for mouse press/release
        self.plot_widget.installEventFilter(self)

        layout.addWidget(self.plot_widget)
        self.setLayout(layout)

        # Timer for plot refresh
        self.timer = QTimer()
        self.timer.timeout.connect(self.update_plot)

    def eventFilter(self, obj, event):
        """Event filter for mouse press/release on the plot."""
        if obj == self.plot_widget and isinstance(event, QMouseEvent):
            if event.type() == QMouseEvent.Type.MouseButtonPress:
                if event.button() == Qt.LeftButton and self.is_paused:
                    # Mouse press: start drag selection
                    viewbox = self.plot_widget.getViewBox()
                    scene_pos = self.plot_widget.mapToScene(event.pos())
                    if viewbox.sceneBoundingRect().contains(scene_pos):
                        mouse_point = viewbox.mapSceneToView(scene_pos)
                        mouse_x = mouse_point.x()
                        self.is_dragging = True
                        self.drag_start_pos = scene_pos
                        self.drag_start_time = mouse_x
                        # Show selection region
                        self.selection_region.setRegion([mouse_x, mouse_x])
                        self.selection_region.show()
                        # Disable plot mouse interaction to avoid panning while dragging
                        self.plot_widget.setMouseEnabled(x=False, y=False)
                        return True  # block default mouse handling

            elif event.type() == QMouseEvent.Type.MouseButtonRelease:
                if event.button() == Qt.LeftButton and self.is_dragging:
                    # Mouse release: end drag
                    self.is_dragging = False
                    # Restore plot mouse interaction
                    self.plot_widget.setMouseEnabled(x=True, y=True)
                    # Keep selection region and statistics visible
                    return True  # block default mouse handling

        return super().eventFilter(obj, event)

    def updateViews(self):
            self.current_view.setGeometry(self.plot_widget.getViewBox().sceneBoundingRect())
            self.current_view.linkedViewChanged(self.plot_widget.getViewBox(), self.current_view.XAxis)

    def on_mouse_moved(self, pos):
        """Handle mouse move; show point info only while paused."""
        # Tooltip only while paused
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

        # Convert scene coords to view (data) coords
        viewbox = self.plot_widget.getViewBox()

        # While dragging, update selection region
        if self.is_dragging and viewbox.sceneBoundingRect().contains(pos):
            mouse_point = viewbox.mapSceneToView(pos)
            mouse_x = mouse_point.x()

            # Update selection region
            start_time = min(self.drag_start_time, mouse_x)
            end_time = max(self.drag_start_time, mouse_x)
            self.selection_region.setRegion([start_time, end_time])

            # Compute statistics for the selected range
            self.update_selection_statistics(start_time, end_time, mouse_point)
            return

        # Normal hover
        if viewbox.sceneBoundingRect().contains(pos):
            # Convert to data coords
            mouse_point = viewbox.mapSceneToView(pos)
            mouse_x = mouse_point.x()
            mouse_y = mouse_point.y()

            # Find nearest data point by X (time)
            if len(self.time_list) > 0:
                # Use numpy to find nearest index
                time_array = np.array(self.time_list)
                idx = np.argmin(np.abs(time_array - mouse_x))

                # Read that point
                time_val = self.time_list[idx]
                voltage_val = self.voltage_list[idx]
                current_val = self.current_list[idx]

                # Format time (ms timestamp -> readable string)
                try:
                    time_str = datetime.fromtimestamp(time_val / 1000.0).strftime('%H:%M:%S.%f')[:-3]
                except (ValueError, OSError):
                    # Invalid timestamp: show raw value
                    time_str = f"{time_val:.0f} ms"

                # Update tooltip text
                tooltip_text = f"Time: {time_str}\nVoltage: {voltage_val:.2f} V\nCurrent: {current_val:.4f} mA"
                self.tooltip.setText(tooltip_text)

                # Place tooltip near mouse; slight offset so it does not cover the cursor
                offset_x = (viewbox.viewRange()[0][1] - viewbox.viewRange()[0][0]) * 0.02
                self.tooltip.setPos(mouse_x + offset_x, mouse_y)
                self.tooltip.show()
            else:
                self.tooltip.hide()
        else:
            self.tooltip.hide()

    def update_selection_statistics(self, start_time, end_time, mouse_point):
        """Compute statistics for the selected range and update the tooltip."""
        if len(self.time_list) == 0:
            return

        # Find indices inside the selection
        time_array = np.array(self.time_list)
        mask = (time_array >= start_time) & (time_array <= end_time)
        indices = np.where(mask)[0]

        if len(indices) == 0:
            # No points in range: hide tooltip
            self.tooltip.hide()
            return

        # Averages and energy
        selected_voltages = [self.voltage_list[i] for i in indices]
        selected_currents = [self.current_list[i] for i in indices]
        selected_times = [self.time_list[i] for i in indices]

        avg_voltage = np.mean(selected_voltages)
        avg_current = np.mean(selected_currents)

        # Energy: integrate over each time segment
        # Energy = Σ(V * I_A * dt_s); current is in mA, convert to A
        total_energy_joules = 0.0
        if len(selected_times) > 1:
            # Accumulate energy per segment
            for i in range(len(selected_times) - 1):
                dt = (selected_times[i + 1] - selected_times[i]) / 1000.0  # seconds
                # Use average of adjacent points as segment power
                v_avg = (selected_voltages[i] + selected_voltages[i + 1]) / 2.0
                i_avg = (selected_currents[i] + selected_currents[i + 1]) / 2.0
                # Power = V * I, energy = power * time
                power_watts = v_avg * (i_avg / 1000.0)  # watts
                total_energy_joules += power_watts * dt
        elif len(selected_times) == 1:
            # Single point: estimate with averages
            time_span_seconds = (end_time - start_time) / 1000.0
            total_energy_joules = avg_voltage * (avg_current / 1000.0) * time_span_seconds

        # Convert to mWh: 1 J = 1 W·s = (1/3600) Wh = (1000/3600) mWh
        # energy_mWh = energy_J / 3.6
        energy_mwh = total_energy_joules / 3.6

        # Format time range
        try:
            start_time_str = datetime.fromtimestamp(start_time / 1000.0).strftime('%H:%M:%S.%f')[:-3]
            end_time_str = datetime.fromtimestamp(end_time / 1000.0).strftime('%H:%M:%S.%f')[:-3]
        except (ValueError, OSError):
            start_time_str = f"{start_time:.0f} ms"
            end_time_str = f"{end_time:.0f} ms"

        # Update tooltip text
        tooltip_text = (
            f"Time range: {start_time_str} ~ {end_time_str}\n"
            f"Avg voltage: {avg_voltage:.2f} V\n"
            f"Avg current: {avg_current:.4f} mA\n"
            f"Energy: {energy_mwh:.6f} mWh"
        )
        self.tooltip.setText(tooltip_text)

        # Place tooltip near mouse
        viewbox = self.plot_widget.getViewBox()
        offset_x = (viewbox.viewRange()[0][1] - viewbox.viewRange()[0][0]) * 0.02
        self.tooltip.setPos(end_time + offset_x, mouse_point.y())
        self.tooltip.show()

    # Plot refresh every 100 ms
    def update_plot(self):
        if len(self.time_list) == 0:
            return  # skip empty data
        self.voltage_curve.setData(self.time_list, self.voltage_list)
        self.current_curve.setData(self.time_list, self.current_list)

        # Auto-scroll to latest data only when not paused
        if not self.is_paused:
            self.plot_widget.setXRange(self.time_list[-1] - self.time_window_ms, self.time_list[-1])

    def on_setting_voltage(self, value):
        voltage = value * 0.1  # slider unit = 100 mV

        # Send voltage set command to device
        self.DevTP.set_voltage(voltage)

        self.label.setText(f"Voltage: {voltage:.2f} V")

    def on_setting_sample_interval(self, value):
        sample_interval = value * 1  # convert back to ms
        self.DevTP.set_sample_interval(sample_interval)
        self.sampleIntervalLabel.setText(f"Sample Interval: {sample_interval} ms")

    def on_open_btn(self):
        self.time_list.clear()
        self.current_list.clear()
        self.voltage_list.clear()
        self.DevTP.send_open_packet()
        self.timer.start(100)   # refresh every 100 ms

    def on_close_btn(self):
        self.DevTP.send_close_packet()
        self.timer.stop()
        self.time_list.clear()
        self.current_list.clear()
        self.voltage_list.clear()
        self.is_paused = False
        self.pause_btn.setText("Pause")

    def on_pause_btn(self):
        """Pause / resume button handler."""
        self.is_paused = not self.is_paused
        if self.is_paused:
            self.pause_btn.setText("Resume")
            # On pause: save current X range (zoom), do not change view
            viewbox = self.plot_widget.getViewBox()
            x_range = viewbox.viewRange()[0]  # current X range [min, max]
            self.paused_x_range = x_range
            # Derive time_window_ms from current range to keep zoom on resume
            if x_range[1] > x_range[0]:
                self.time_window_ms = x_range[1] - x_range[0]
        else:
            self.pause_btn.setText("Pause")
            # On resume: hide tooltip/selection, resume auto-scroll with saved zoom
            self.tooltip.hide()
            self.selection_region.hide()
            self.is_dragging = False
            # Ensure mouse interaction is restored
            self.plot_widget.setMouseEnabled(x=True, y=True)
            if len(self.time_list) > 0:
                self.plot_widget.setXRange(self.time_list[-1] - self.time_window_ms, self.time_list[-1])

    def on_power_output_mode_btn(self):
        self.DevTP.send_select_mode_packet(b'\x01')

    def on_series_connection_mode_btn(self):
        self.DevTP.send_select_mode_packet(b'\x00')

    def on_zoom_in(self):
        """Shrink time window to show a shorter span."""
        self.time_window_ms = max(1000, self.time_window_ms * 0.7)  # min 1 s
        # If not paused, update view immediately
        if not self.is_paused and len(self.time_list) > 0:
            self.plot_widget.setXRange(self.time_list[-1] - self.time_window_ms, self.time_list[-1])

    def on_zoom_out(self):
        """Expand time window to show a longer span."""
        self.time_window_ms = min(86400000, self.time_window_ms * 1.5)  # max 24 hours
        # If not paused, update view immediately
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
