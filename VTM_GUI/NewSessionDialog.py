from PyQt5.QtWidgets import (
    QDialog, QLabel, QLineEdit, QComboBox, QPushButton,
    QVBoxLayout, QHBoxLayout, QFormLayout, QMessageBox, QWidget, QScrollArea, QSizePolicy
)
from PyQt5.QtCore import Qt
import ipaddress
import uuid


class NewSessionDialog(QDialog):
    def __init__(self, parent=None):
        super().__init__(parent)
        self.setWindowTitle("➕ Add New Session")
        self.setModal(True)
        self.resize(900, 700)
        self.setMinimumWidth(900)

        self.fields = {}

        # Layout for form content
        form_layout = QVBoxLayout()
        form_layout.setSpacing(20)

        # 🔷 Source A
        form_layout.addWidget(QLabel("🔷 Source A"))
        form_a = QFormLayout()
        form_a.setLabelAlignment(Qt.AlignRight)

        for key in ["A: IP", "A: RTP Port", "A: RTCP Port", "A: MTU"]:
            field = QLineEdit()
            self.fields[key] = field
            form_a.addRow(QLabel(key), field)

        codec_a = QComboBox()
        codec_a.addItems(["", "Ulaw", "Alaw", "Speex", "Opus"])
        self.fields["A: Codec"] = codec_a
        form_a.addRow(QLabel("A: Codec"), codec_a)
        form_layout.addLayout(form_a)

        # 🔶 Source B
        form_layout.addWidget(QLabel("🔶 Source B"))
        form_b = QFormLayout()
        form_b.setLabelAlignment(Qt.AlignRight)

        for key in ["B: IP", "B: RTP Port", "B: RTCP Port", "B: MTU"]:
            field = QLineEdit()
            self.fields[key] = field
            form_b.addRow(QLabel(key), field)

        codec_b = QComboBox()
        codec_b.addItems(["", "Ulaw", "Alaw", "Speex", "Opus"])
        self.fields["B: Codec"] = codec_b
        form_b.addRow(QLabel("B: Codec"), codec_b)
        form_layout.addLayout(form_b)

        # Put form layout in scrollable container
        form_widget = QWidget()
        form_widget.setLayout(form_layout)

        scroll = QScrollArea()
        scroll.setWidgetResizable(True)
        scroll.setWidget(form_widget)

        # ✅ Submit button (outside scroll)
        self.create_button = QPushButton("✅ Create Session")
        self.create_button.clicked.connect(self.validate_and_accept)
        self.create_button.setFixedHeight(50)
        self.create_button.setSizePolicy(QSizePolicy.Expanding, QSizePolicy.Fixed)

        button_layout = QHBoxLayout()
        button_layout.addStretch()
        button_layout.addWidget(self.create_button)
        button_layout.addStretch()

        # Full dialog layout
        dialog_layout = QVBoxLayout()
        dialog_layout.addWidget(scroll)
        dialog_layout.addSpacing(10)
        dialog_layout.addLayout(button_layout)
        self.setLayout(dialog_layout)

        self.create_button.setFixedHeight(75)

        self.setStyleSheet("""
                    QDialog {
                        background-color: #2f3136;
                        color: #ffffff;
                        border-radius: 16px;
                        padding: 18px;
                        font-family: 'Segoe UI', sans-serif;
                    }

                    QLabel {
                        font-size: 13pt;
                        color: #e4e6eb;
                        padding-bottom: 4px;
                    }

                    QLineEdit, QComboBox {
                        background-color: #202225;
                        color: #f0f0f0;
                        border: 1px solid #4f545c;
                        padding: 10px 16px;
                        font-size: 12pt;
                        border-radius: 12px;
                        min-height: 38px;
                        margin-bottom: 10px;
                    }

                    QLineEdit:focus, QComboBox:focus {
                        border: 1px solid #7289da;
                        background-color: #2e3238;
                    }

                    QComboBox QAbstractItemView {
                        background-color: #2b2f33;
                        selection-background-color: #5865f2;
                        color: #ffffff;
                        border: 1px solid #4f545c;
                        padding: 6px;
                        outline: none;
                    }

                    QPushButton {
                        padding: 20px 50px;
                        background-color: #43b581;
                        color: white;
                        font-weight: 600;
                        font-size: 15pt;
                        border: none;
                        border-radius: 18px;
                        box-shadow: 0 6px 18px rgba(0, 0, 0, 0.3);
                    }

                    QPushButton:hover {
                        background-color: #3fa374;
                    }

                    QPushButton:pressed {
                        background-color: #3ba55d;
                    }
                """)

    def validate(self):
        def is_valid_ip(ip):
            try:
                ipaddress.ip_address(ip)
                return True
            except ValueError:
                return False

        def is_valid_port(p):
            try:
                p = int(p)
                return 0 <= p <= 65535
            except:
                return False

        def is_valid_mtu(m):
            try:
                m = int(m)
                return m > 0
            except:
                return False

        def is_valid_codec(c):
            return c in {"Ulaw", "Alaw", "Speex", "Opus"}

        # validate both sources
        for side in ["A", "B"]:
            ip = self.fields[f"{side}: IP"].text().strip()
            rtp = self.fields[f"{side}: RTP Port"].text().strip()
            rtcp = self.fields[f"{side}: RTCP Port"].text().strip()
            mtu = self.fields[f"{side}: MTU"].text().strip()
            codec = self.fields[f"{side}: Codec"].currentText().strip()

            if not is_valid_ip(ip):
                self.show_error(f"{side}: IP is invalid")
                return False
            if not is_valid_port(rtp):
                self.show_error(f"{side}: RTP Port must be between 0–65535")
                return False
            if not is_valid_port(rtcp):
                self.show_error(f"{side}: RTCP Port must be between 0–65535")
                return False
            if not is_valid_mtu(mtu):
                self.show_error(f"{side}: MTU must be a positive integer")
                return False
            if not is_valid_codec(codec):
                self.show_error(f"{side}: Codec must be selected from list")
                return False

        return True

    def validate_and_accept(self):
        if self.validate():
            self.accept()

    def show_error(self, message):
        msg = QMessageBox(self)
        msg.setWindowTitle("Validation Error")
        msg.setIcon(QMessageBox.Warning)
        msg.setText(message)
        msg.exec_()

    @property
    def session_data(self):
        result = {}
        for key, widget in self.fields.items():
            if isinstance(widget, QLineEdit):
                result[key] = widget.text().strip()
            elif isinstance(widget, QComboBox):
                result[key] = widget.currentText().strip()
        return result

    @property
    def formatted_session(self):
        return {
            "sourceA": {
                "ip": self.fields["A: IP"].text().strip(),
                "rtp_port": int(self.fields["A: RTP Port"].text().strip()),
                "rtcp_port": int(self.fields["A: RTCP Port"].text().strip()),
                "codec": self.fields["A: Codec"].currentText().strip(),
                "max_packet_size": int(self.fields["A: MTU"].text().strip()),
            },
            "sourceB": {
                "ip": self.fields["B: IP"].text().strip(),
                "rtp_port": int(self.fields["B: RTP Port"].text().strip()),
                "rtcp_port": int(self.fields["B: RTCP Port"].text().strip()),
                "codec": self.fields["B: Codec"].currentText().strip(),
                "max_packet_size": int(self.fields["B: MTU"].text().strip()),
            },
        }



