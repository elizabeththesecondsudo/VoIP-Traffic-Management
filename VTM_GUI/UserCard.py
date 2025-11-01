from PyQt5.QtWidgets import QWidget, QLabel, QVBoxLayout, QSizePolicy
from PyQt5.QtGui import QPixmap, QColor, QPainter
from PyQt5.QtCore import Qt
from QosGraphDialog import QosGraphDialog
from datetime import datetime


class UserCard(QWidget):
    def __init__(self, ip, rtp_port, codec):
        super().__init__()

        self._qos_dialog = None
        self.ip = ip
        self.rtp_port = rtp_port
        self.codec = codec
        self.packet_loss = 0.0
        self.jitter = 0.0
        self.status = "idle"

        self.qos_history = {
            "jitter": [],
            "loss": [],
            "timestamps": []
        }

        self.status_icon = QLabel()
        self.status_icon.setObjectName("avatar")
        self.status_icon.setFixedSize(100, 100)
        self.status_icon.setToolTip("Click to view QoS graph")
        self.status_icon.mousePressEvent = self.show_qos_dialog

        self.name_label = QLabel(f"{self.ip}:{self.rtp_port}")
        self.name_label.setObjectName("name_label")
        self.name_label.setAlignment(Qt.AlignCenter)
        self.name_label.setWordWrap(True)
        self.name_label.setSizePolicy(QSizePolicy.Expanding, QSizePolicy.MinimumExpanding)

        self.codec_label = QLabel(f"🎵 {self.codec}")
        self.codec_label.setObjectName("codec_label")
        self.codec_label.setAlignment(Qt.AlignCenter)

        self.qos_label = QLabel(self.qos_text())
        self.qos_label.setObjectName("qos_label")
        self.qos_label.setAlignment(Qt.AlignCenter)
        self.qos_label.setWordWrap(True)
        self.qos_label.setMinimumHeight(110)
        self.qos_label.setToolTip(
            "Network Quality:\n📶 Packet Loss – Lost packets during transmission\n🔄 "
            "Jitter – Variation in packet arrival times"
        )

        self.quality_label = QLabel("🟤 Unknown")
        self.quality_label.setObjectName("quality_label_unknown")
        self.quality_label.setAlignment(Qt.AlignCenter)
        self.quality_label.setToolTip(
            "Call quality based on jitter and packet loss:\n"
            "🟢 Good: <1% loss & <30ms jitter\n"
            "🟡 Fair: 1–5% loss or 30–70ms jitter\n"
            "🔴 Poor: >5% loss or >70ms jitter"
        )

        layout = QVBoxLayout()
        layout.setAlignment(Qt.AlignCenter)
        layout.setSpacing(12)
        layout.addWidget(self.status_icon)
        layout.addWidget(self.name_label)
        layout.addWidget(self.codec_label)
        layout.addWidget(self.qos_label)
        layout.addWidget(self.quality_label)

        self.setLayout(layout)
        self.setMinimumWidth(280)
        self.setFixedHeight(500)

        self._style()

        self._update_icon()

    def _update_icon(self):
        diameter = 100
        pixmap = QPixmap(diameter, diameter)
        pixmap.fill(Qt.transparent)

        painter = QPainter(pixmap)
        painter.setRenderHint(QPainter.Antialiasing)

        color = "#747f8d"
        if self.status == "talking":
            color = "#43b581"
        elif self.status == "disconnected":
            color = "#f04747"

        painter.setBrush(QColor(color))
        painter.setPen(Qt.NoPen)
        painter.drawEllipse(0, 0, diameter, diameter)
        painter.end()

        self.status_icon.setPixmap(pixmap)

    def update_status(self, status):
        self.status = status
        self._update_icon()

    def update_qos(self, packet_loss, jitter):
        self.packet_loss = packet_loss
        self.jitter = jitter
        self.qos_label.setText(self.qos_text())
        self.update_quality_indicator()

        now = datetime.now().strftime("%H:%M:%S")
        self.qos_history["jitter"].append(jitter)
        self.qos_history["loss"].append(packet_loss)
        self.qos_history["timestamps"].append(now)

        for key in self.qos_history:
            self.qos_history[key] = self.qos_history[key][-100:]

        if hasattr(self, "_qos_dialog") and self._qos_dialog.isVisible():
            self._qos_dialog.update_data(
                jitter_list=self.qos_history["jitter"],
                loss_list=self.qos_history["loss"],
                timestamps=self.qos_history["timestamps"]
            )

    def qos_text(self):
        return (
            "<div style='line-height: 140%; text-align: center;'>"
            f"<b>📶 Packet Loss:</b> {self.packet_loss:.1f}%<br>"
            f"<b>🔄 Jitter:</b> {self.jitter:.1f} ms"
            "</div>"
        )

    def show_qos_dialog(self, event=None):
        if hasattr(self, "_qos_dialog") and self._qos_dialog.isVisible():
            self._qos_dialog.raise_()
            self._qos_dialog.activateWindow()
        else:
            self._qos_dialog = QosGraphDialog(
                ip_port=f"{self.ip}:{self.rtp_port}",
                jitter_list=self.qos_history["jitter"],
                loss_list=self.qos_history["loss"],
                timestamps=self.qos_history["timestamps"],
                parent=self
            )
            self._qos_dialog.show()

    def update_quality_indicator(self):
        if self.jitter == 0 and self.packet_loss == 0:
            self.quality_label.setText("🟤 Unknown")
            self.quality_label.setObjectName("quality_label_unknown")
        elif self.packet_loss > 5 or self.jitter > 70:
            self.quality_label.setText("🔴 Poor")
            self.quality_label.setObjectName("quality_label_poor")
        elif self.packet_loss > 1 or self.jitter > 30:
            self.quality_label.setText("🟡 Fair")
            self.quality_label.setObjectName("quality_label_fair")
        else:
            self.quality_label.setText("🟢 Good")
            self.quality_label.setObjectName("quality_label_good")

        self.quality_label.setStyleSheet("")

    def _style(self):
        self.setStyleSheet("""
            QWidget {
                background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                                            stop:0 #1e1f23, stop:1 #2c2f33);
                border-radius: 22px;
                border: 1px solid #3a3d41;
                font-family: 'Segoe UI', sans-serif;
                font-size: 11pt;
                color: #ffffff;
                padding: 20px;
            }

            QLabel {
                margin-top: 6px;
            }

            QLabel#avatar {
                border-radius: 50px;
                background-color: #36393f;
                box-shadow: 0 4px 14px rgba(0, 0, 0, 0.4);
            }

            QLabel#name_label {
                font-size: 18pt;
                font-weight: 900;
                padding: 14px;
                background-color: rgba(255, 255, 255, 0.05);
                border-radius: 14px;
            }

            QLabel#codec_label {
                font-size: 12pt;
                color: #a8a8aa;
                font-style: italic;
                background-color: rgba(255, 255, 255, 0.03);
                border-radius: 10px;
                padding: 5px 14px;
            }

            QLabel#qos_label {
                font-size: 13pt;
                color: #00d48f;
                background-color: rgba(0, 212, 143, 0.15);
                padding: 18px 26px;
                border-radius: 14px;
                font-weight: 600;
                margin-top: 14px;
                line-height: 140%;
            }

            QLabel#quality_label_unknown {
                font-size: 11pt;
                font-weight: bold;
                padding: 6px 14px;
                border-radius: 10px;
                background-color: rgba(255,255,255,0.07);
                border: 1px solid rgba(255,255,255,0.1);
                color: #999999;
            }

            QLabel#quality_label_good {
                color: #43b581;
                font-weight: bold;
                font-size: 11pt;
                padding: 6px 14px;
                border-radius: 10px;
                background-color: rgba(255,255,255,0.07);
                border: 1px solid rgba(255,255,255,0.1);
            }

            QLabel#quality_label_fair {
                color: #faa61a;
                font-weight: bold;
                font-size: 11pt;
                padding: 6px 14px;
                border-radius: 10px;
                background-color: rgba(255,255,255,0.07);
                border: 1px solid rgba(255,255,255,0.1);
            }

            QLabel#quality_label_poor {
                color: #f04747;
                font-weight: bold;
                font-size: 11pt;
                padding: 6px 14px;
                border-radius: 10px;
                background-color: rgba(255,255,255,0.07);
                border: 1px solid rgba(255,255,255,0.1);
            }
        """)
