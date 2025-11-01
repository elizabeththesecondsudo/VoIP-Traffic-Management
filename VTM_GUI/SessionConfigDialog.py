from PyQt5.QtWidgets import (
    QDialog, QVBoxLayout, QFormLayout, QLineEdit, QPushButton,
    QMessageBox, QButtonGroup, QHBoxLayout
)
from PyQt5.QtCore import Qt
import socket
import json
import os
from ConfigEditorDialog import ConfigEditorDialog


class SessionConfigDialog(QDialog):
    def __init__(self, session_id, source_label, source_data, parent=None):
        super().__init__(parent)
        self.setWindowTitle(f"🎙️ Edit {source_label} – {session_id}")
        self.resize(900, 520)
        self.setMinimumWidth(900)

        self.session_id = session_id
        self.source_label = source_label  # "sourceA" or "sourceB"
        self.source_data = source_data
        self.inputs = {}

        self._style()

        self.layout = QVBoxLayout(self)
        self.form_layout = QFormLayout()
        self.layout.addLayout(self.form_layout)

        self.inputs['ip'] = QLineEdit(source_data.get('ip', ''))
        self.inputs['rtp_port'] = QLineEdit(str(source_data.get('rtp_port', '')))
        self.inputs['rtcp_port'] = QLineEdit(str(source_data.get('rtcp_port', '')))
        self.inputs['max_packet_size'] = QLineEdit(str(source_data.get('max_packet_size', '')))

        self.form_layout.addRow("IP Address:", self.inputs['ip'])
        self.form_layout.addRow("RTP Port:", self.inputs['rtp_port'])
        self.form_layout.addRow("RTCP Port:", self.inputs['rtcp_port'])
        self.form_layout.addRow("Max Packet Size:", self.inputs['max_packet_size'])

        # Codec selection
        self.codec_group = QButtonGroup(self)
        codec_layout = QHBoxLayout()
        self.codec_buttons = {}

        for codec in ["Alaw", "Speex", "Ulaw", "Opus"]:
            btn = QPushButton(codec)
            btn.setCheckable(True)
            if codec.lower() == source_data.get('codec', '').lower():
                btn.setChecked(True)
            self.codec_group.addButton(btn)
            self.codec_buttons[codec] = btn
            codec_layout.addWidget(btn)

        self.form_layout.addRow("Codec:", codec_layout)

        self.save_button = QPushButton("💾 Save")
        self.save_button.clicked.connect(self.save_config)
        self.layout.addWidget(self.save_button, alignment=Qt.AlignRight)

    def get_selected_codec(self):
        for codec, btn in self.codec_buttons.items():
            if btn.isChecked():
                return codec
        return ""

    def save_config(self):
        try:
            ip = self.inputs['ip'].text()
            socket.inet_aton(ip)  # validate IP

            rtp = int(self.inputs['rtp_port'].text())
            rtcp = int(self.inputs['rtcp_port'].text())
            mtu = int(self.inputs['max_packet_size'].text())
            codec = self.get_selected_codec()

            if not codec:
                raise ValueError("Please select a codec.")

            if not (0 < rtp < 65536 and 0 < rtcp < 65536):
                raise ValueError("Ports must be between 1–65535.")

            if mtu < 100 or mtu > 2000:
                raise ValueError("Max packet size must be between 100–2000.")

            new_data = {
                "ip": ip,
                "rtp_port": rtp,
                "rtcp_port": rtcp,
                "max_packet_size": mtu,
                "codec": codec
            }

            # 🔁 Update the JSON config file
            config_path = "C:/Users/ofek/yd-project/VTM_engine/Rules.json"
            if not os.path.exists(config_path):
                raise FileNotFoundError(f"Configuration file not found at:\n{config_path}")

            with open(config_path, "r") as f:
                config = json.load(f)

            if self.session_id not in config.get("sessions", {}):
                raise ValueError(f"Session '{self.session_id}' not found in config.")

            config["sessions"][self.session_id][self.source_label] = new_data

            with open(config_path, "w") as f:
                json.dump(config, f, indent=4)

            QMessageBox.information(self, "Saved", f"{self.source_label} updated in session '{self.session_id}'.")
            self.close()

        except Exception as e:
            QMessageBox.critical(self, "Error", str(e))

    def _style(self):
        self.setStyleSheet("""
            QDialog {
                background-color: #2f3136;
                color: #ffffff;
                border-radius: 16px;
                padding: 20px;
            }

            QLabel {
                font-size: 11.5pt;
                color: #dddddd;
                padding-bottom: 4px;
            }

            QLineEdit {
                background-color: #202225;
                color: #ffffff;
                border: 1px solid #4f545c;
                padding: 10px 14px;
                border-radius: 12px;
                font-size: 11pt;
                selection-background-color: #5865f2;
            }

            QLineEdit:focus {
                border: 1px solid #7289da;
                background-color: #2b2f33;
            }

            QPushButton {
                padding: 10px 20px;
                background-color: #7289da;
                color: white;
                font-weight: bold;
                font-size: 11pt;
                border: none;
                border-radius: 12px;
                box-shadow: 0 4px 12px rgba(0,0,0,0.3);
                transition: background-color 0.3s ease;
            }

            QPushButton:hover {
                background-color: #677bc4;
            }

            QPushButton:checked {
                background-color: #43b581;
                color: white;
            }

            QFormLayout {
                padding-top: 8px;
            }
        """)
