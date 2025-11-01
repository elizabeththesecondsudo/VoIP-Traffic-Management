from PyQt5.QtWidgets import QDialog, QVBoxLayout, QFormLayout, QLineEdit, QPushButton, QComboBox, QMessageBox
from PyQt5.QtCore import Qt
import json
import os

CONFIG_PATH = "C:/Users/ofek/yd-project/VTM_engine/Rules.json"


class ConfigEditorDialog(QDialog):
    def __init__(self, parent=None):
        super().__init__(parent)
        self.config = None
        self.setWindowTitle("⚙️ Global Configuration")
        self.resize(800, 600)
        self.setMinimumWidth(800)

        self._style()

        self.inputs = {}
        self.layout = QVBoxLayout(self)
        self.form_layout = QFormLayout()
        self.layout.addLayout(self.form_layout)

        self.load_config()

        self.save_button = QPushButton("💾 Save & Apply")
        self.save_button.clicked.connect(self.save_config)
        self.layout.addWidget(self.save_button, alignment=Qt.AlignRight)

    def load_config(self):
        if not os.path.exists(CONFIG_PATH):
            QMessageBox.critical(self, "Error", f"Cannot find config file at:\n{CONFIG_PATH}")
            self.close()
            return

        with open(CONFIG_PATH, "r") as f:
            self.config = json.load(f)

        self.inputs['rtp_port'] = QLineEdit(str(self.config['networking'].get('rtp_port', '')))
        self.inputs['rtcp_port'] = QLineEdit(str(self.config['networking'].get('rtcp_port', '')))
        self.inputs['frontend_port'] = QLineEdit(str(self.config['networking'].get('frontend_port', '')))
        self.inputs['file_path'] = QLineEdit(self.config['logging'].get('file_path', ''))

        self.inputs['log_filter'] = QComboBox()
        self.inputs['log_filter'].addItems([
            "trace", "debug", "info", "warning", "error", "fatal"
        ])
        current_level = self.config['logging'].get('log_filter', 'info').lower()
        idx = self.inputs['log_filter'].findText(current_level)
        self.inputs['log_filter'].setCurrentIndex(idx if idx != -1 else 2)

        self.form_layout.addRow("RTP Port:", self.inputs['rtp_port'])
        self.form_layout.addRow("RTCP Port:", self.inputs['rtcp_port'])
        self.form_layout.addRow("Frontend Port:", self.inputs['frontend_port'])
        self.form_layout.addRow("Log File Path:", self.inputs['file_path'])
        self.form_layout.addRow("Log Level:", self.inputs['log_filter'])

    def save_config(self):
        try:
            for key in ['rtp_port', 'rtcp_port', 'frontend_port']:
                val = int(self.inputs[key].text())
                if not (0 < val < 65536):
                    raise ValueError(f"{key} must be a valid port")
                self.config['networking'][key] = val

            self.config['logging']['file_path'] = self.inputs['file_path'].text()
            self.config['logging']['log_filter'] = self.inputs['log_filter'].currentText()

            with open(CONFIG_PATH, "w") as f:
                json.dump(self.config, f, indent=4)

            QMessageBox.information(self, "Saved", "Configuration saved successfully.")
            self.accept()
        except Exception as e:
            QMessageBox.critical(self, "Error", str(e))

    def _style(self):
        self.setStyleSheet("""
            QDialog {
                background-color: #1e1f22;
                color: #ffffff;
                border-radius: 18px;
                padding: 24px;
                font-family: 'Segoe UI', sans-serif;
            }

            QLabel {
                font-size: 13pt;
                color: #e0e0e0;
                padding: 4px 0;
            }

            QLineEdit, QComboBox {
                background-color: #2b2f31;
                color: #f0f0f0;
                border: 1px solid #444;
                padding: 12px 16px;
                font-size: 12pt;
                border-radius: 12px;
                selection-background-color: #7289da;
                margin-bottom: 8px;
            }

            QLineEdit:hover, QComboBox:hover {
                background-color: #32353b;
                border: 1px solid #5c6fb5;
            }

            QLineEdit:focus, QComboBox:focus {
                border: 1px solid #7289da;
                background-color: #373b41;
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
                padding: 16px 36px;
                background-color: #5865f2;
                color: white;
                font-weight: bold;
                font-size: 13.5pt;
                border: none;
                border-radius: 14px;
                box-shadow: 0 6px 16px rgba(0, 0, 0, 0.4);
                transition: background-color 0.3s ease;
            }

            QPushButton:hover {
                background-color: #4752c4;
            }

            QPushButton:pressed {
                background-color: #3b45a5;
            }

            QFormLayout {
                padding-top: 24px;
                spacing: 20px;
            }
        """)


