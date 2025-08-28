from PyQt5.QtWidgets import QWidget, QLabel, QPushButton, QVBoxLayout, QHBoxLayout, QGroupBox
from PyQt5.QtCore import Qt, QTimer, QDateTime
from UserCard import UserCard
from PyQt5.QtWidgets import QFileDialog
import json


class SessionWindow(QWidget):
    def __init__(self, session_info, parent=None):
        super().__init__(parent)
        self.session_id = session_info.get("session_id")
        self.session_info = session_info
        self.is_ended = "end_time" in session_info
        self.start_time = session_info.get("start_time")  # ISO string
        self.end_time = session_info.get("end_time")      # Optional

        self.setAttribute(Qt.WA_DeleteOnClose)
        self.setWindowFlag(Qt.Window)
        self.setWindowTitle(f"Session: {self.session_id}")
        self.resize(1200, 900)

        # --- Status + Timer ---
        self.status_label = QLabel()
        self.status_label.setObjectName("status_label")
        self.update_status_bar()

        self.timer_label = QLabel()
        self.timer_label.setObjectName("timer_label")

        self.back_button = QPushButton("⬅ Back")
        self.back_button.clicked.connect(self.close)

        self.export_button = QPushButton("📤 Export")
        self.export_button.clicked.connect(self.export_session)

        header_layout = QHBoxLayout()
        header_layout.addWidget(self.status_label)
        header_layout.addWidget(self.timer_label)
        header_layout.addStretch()
        header_layout.addWidget(self.back_button)
        header_layout.addWidget(self.export_button)

        # --- User Cards ---
        sa = self.session_info.get("sourceA", {})
        sb = self.session_info.get("sourceB", {})

        self.sourceA_card = UserCard(sa.get('ip', 'N/A'), sa.get('rtp_port', 0), sa.get('codec', 'N/A'))
        self.sourceB_card = UserCard(sb.get('ip', 'N/A'), sb.get('rtp_port', 0), sb.get('codec', 'N/A'))

        self.talking_timers = {
            f"{self.sourceA_card.ip}:{self.sourceA_card.rtp_port}": QTimer(self),
            f"{self.sourceB_card.ip}:{self.sourceB_card.rtp_port}": QTimer(self)
        }
        for timer in self.talking_timers.values():
            timer.setSingleShot(True)
            timer.timeout.connect(self._reset_speaking_visuals)

        cards_layout = QHBoxLayout()
        cards_layout.setSpacing(40)
        cards_layout.setContentsMargins(20, 20, 20, 20)
        cards_layout.addStretch()
        cards_layout.addWidget(self.sourceA_card)
        cards_layout.addWidget(self.sourceB_card)
        cards_layout.addStretch()

        users_group = QGroupBox("🔊 Participants")
        users_layout = QVBoxLayout()
        users_layout.addLayout(cards_layout)
        users_group.setLayout(users_layout)

        # --- Layout ---
        main_layout = QVBoxLayout()
        main_layout.setContentsMargins(20, 20, 20, 20)
        main_layout.setSpacing(15)
        main_layout.addLayout(header_layout)
        main_layout.addWidget(users_group)
        self.setLayout(main_layout)

        self.setStyleSheet("""
            QWidget {
                background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                                            stop:0 #2c2f33, stop:1 #1e2124);
                font-family: 'Segoe UI', sans-serif;
                font-size: 11pt;
                color: #ffffff;
            }

            QGroupBox {
                background-color: #23272a;
                border: 1px solid #4f545c;
                border-radius: 20px;
                padding: 24px;
                margin-top: 16px;
                box-shadow: 0 6px 16px rgba(0, 0, 0, 0.4);
            }

            QGroupBox::title {
                subcontrol-origin: margin;
                subcontrol-position: top left;
                padding: 0 12px;
                font-size: 13pt;
                font-weight: bold;
                color: #7289da;
            }

            QPushButton {
                background-color: #7289da;
                border-radius: 10px;
                padding: 10px 20px;
                font-weight: bold;
                font-size: 11pt;
                color: white;
                box-shadow: 0px 4px 12px rgba(0, 0, 0, 0.3);
            }

            QPushButton:hover {
                background-color: #677bc4;
            }

            QLabel#status_label {
                font-size: 14pt;
                font-weight: bold;
                padding: 10px 16px;
                border-radius: 10px;
                background-color: rgba(0,0,0,0.2);
                color: #43b581;
            }

            QLabel#timer_label {
                font-size: 12pt;
                font-weight: 500;
                color: #bbbbbb;
                padding: 8px;
                background-color: rgba(255, 255, 255, 0.05);
                border-radius: 8px;
            }
        """)

        # Timer updater
        if not self.is_ended:
            self.timer = QTimer(self)
            self.timer.timeout.connect(self.update_timer_display)
            self.timer.start(1000)
        else:
            self.update_timer_display()

    def update_status_bar(self):
        if self.is_ended:
            self.status_label.setText("🔴 Ended")
            self.status_label.setStyleSheet("color: #f04747; font-weight: bold;")
            if hasattr(self, "timer"):
                self.timer.stop()
        else:
            self.status_label.setText("🟢 Active")
            self.status_label.setStyleSheet("color: #43b581; font-weight: bold;")

    def update_timer_display(self):
        if not self.start_time:
            self.timer_label.setText("")
            return

        fmt = Qt.ISODate
        start_dt = QDateTime.fromString(self.start_time, fmt)
        end_dt = QDateTime.fromString(self.end_time, fmt) if self.is_ended and self.end_time else QDateTime.currentDateTimeUtc()
        seconds = start_dt.secsTo(end_dt)

        if seconds < 0:
            self.timer_label.setText("Invalid time")
            return

        h = seconds // 3600
        m = (seconds % 3600) // 60
        s = seconds % 60
        self.timer_label.setText(f"⏱ Duration: {h:02}:{m:02}:{s:02}")

    def closeEvent(self, event):
        parent = self.parent()
        if parent and hasattr(parent, "unregister_session_window"):
            parent.unregister_session_window(self.session_id)
        super().closeEvent(event)

    def update_source_status(self, ip_port, status=None, packet_loss=None, jitter=None):
        for card in [self.sourceA_card, self.sourceB_card]:
            full_id = f"{card.ip}:{card.rtp_port}"
            if full_id == ip_port:
                if status == "talking":
                    card.update_status("talking")
                    self._start_talking_timer(full_id)
                elif status == "disconnected":
                    card.update_status("disconnected")
                if packet_loss is not None and jitter is not None:
                    card.update_qos(packet_loss, jitter)

    def _start_talking_timer(self, ip_port):
        timer = self.talking_timers.get(ip_port)
        if timer:
            timer.start(1500)

    def _reset_speaking_visuals(self):
        for card in [self.sourceA_card, self.sourceB_card]:
            if card.status == "talking":
                card.update_status("idle")

    def remove_source(self, ip_port):
        for card in [self.sourceA_card, self.sourceB_card]:
            full_id = f"{card.ip}:{card.rtp_port}"
            if full_id == ip_port:
                card.hide()

    def export_session(self):
        filename, _ = QFileDialog.getSaveFileName(
            self,
            "Export Session",
            f"session_{self.session_id}.json",
            "JSON Files (*.json);;All Files (*)"
        )
        if not filename:
            return

        export_data = {
            "session_id": self.session_id,
            "start_time": self.session_info.get("start_time"),
            "end_time": self.session_info.get("end_time"),
            "sources": {
                "sourceA": self._get_card_export(self.sourceA_card),
                "sourceB": self._get_card_export(self.sourceB_card),
            }
        }

        try:
            with open(filename, "w") as f:
                json.dump(export_data, f, indent=4)
            print(f"✅ Exported session to {filename}")
        except Exception as e:
            print(f"❌ Export failed: {e}")

    @staticmethod
    def _get_card_export(card):
        return {
            "ip": card.ip,
            "rtp_port": card.rtp_port,
            "codec": card.codec,
            "packet_loss": card.packet_loss,
            "jitter": card.jitter
        }
