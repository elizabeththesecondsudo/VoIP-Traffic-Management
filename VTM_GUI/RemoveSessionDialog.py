import json
import os
from PyQt5.QtWidgets import (
    QDialog, QListWidget, QListWidgetItem, QPushButton,
    QVBoxLayout, QMessageBox, QLineEdit
)
from PyQt5.QtCore import Qt
from PyQt5.QtCore import QTimer


class RemoveSessionDialog(QDialog):
    def __init__(self, parent=None):
        super().__init__(parent)
        self.setWindowTitle("🗑️ Remove Session(s)")
        self.setModal(True)
        self.resize(900, 700)
        self.setMinimumHeight(700)
        self.setMinimumWidth(1100)

        self.config_path = "C:/Users/ofek/yd-project/VTM_engine/Rules.json"
        self.all_sessions = {}

        self.search_field = QLineEdit()
        self.search_field.setPlaceholderText("🔍 Search by IP, Port, or Session Name...")
        self.search_field.textChanged.connect(self.filter_sessions)

        self.session_list = QListWidget()
        self.session_list.setSelectionMode(QListWidget.MultiSelection)

        self.remove_button = QPushButton("🗑️ Remove Selected Sessions")
        self.remove_button.clicked.connect(self.remove_selected_sessions)

        # Layout
        layout = QVBoxLayout()
        layout.addWidget(self.search_field)
        layout.addWidget(self.session_list)
        layout.addWidget(self.remove_button)
        self.setLayout(layout)

        self._style()

        self.load_sessions()

    def load_sessions(self):
        self.session_list.clear()
        self.all_sessions.clear()

        if not os.path.exists(self.config_path):
            QMessageBox.critical(self, "Error", "Config file not found.")
            return

        try:
            with open(self.config_path, "r") as f:
                config_data = json.load(f)
        except Exception as e:
            QMessageBox.critical(self, "Error", f"Failed to read config file:\n{e}")
            return

        sessions_dict = config_data.get("sessions", {})
        for session_name, session in sessions_dict.items():
            if not session_name.startswith("session_"):
                continue
            self.all_sessions[session_name] = session

        self.populate_list(self.all_sessions)

    def populate_list(self, sessions):
        self.session_list.clear()
        for session_name, session in sessions.items():
            a = session.get("sourceA", {})
            b = session.get("sourceB", {})
            item_text = f"{session_name} — A: {a.get('ip', '?')}:{a.get('rtp_port', '?')} | " \
                        f"B: {b.get('ip', '?')}:{b.get('rtp_port', '?')}"
            item = QListWidgetItem(item_text)
            item.setData(Qt.UserRole, session_name)
            self.session_list.addItem(item)

    def filter_sessions(self, text):
        QTimer.singleShot(0, lambda: self._apply_filter(text))

    def _apply_filter(self, text):
        text = text.strip().lower()

        ip_filter = None
        port_filter = None

        if ":" in text:
            parts = text.split(":")
            if len(parts) == 2:
                ip_filter = parts[0]
                try:
                    port_filter = int(parts[1])
                except ValueError:
                    port_filter = None

        self.session_list.clear()

        for name, session in self.all_sessions.items():
            src_a = session.get("sourceA", {})
            src_b = session.get("sourceB", {})

            ip_a = str(src_a.get("ip", "")).lower()
            ip_b = str(src_b.get("ip", "")).lower()
            ports_a = {str(src_a.get("rtp_port", "")), str(src_a.get("rtcp_port", ""))}
            ports_b = {str(src_b.get("rtp_port", "")), str(src_b.get("rtcp_port", ""))}

            match = False

            if ip_filter and port_filter is not None:
                if ((ip_a == ip_filter and str(port_filter) in ports_a) or
                        (ip_b == ip_filter and str(port_filter) in ports_b)):
                    match = True
            else:
                search_blob = f"{name} {ip_a} {' '.join(ports_a)} {ip_b} {' '.join(ports_b)}"
                if text in search_blob:
                    match = True

            if match:
                item_text = f"{name} — A: {src_a.get('ip', '?')}:{src_a.get('rtp_port', '?')} | " \
                            f"B: {src_b.get('ip', '?')}:{src_b.get('rtp_port', '?')}"
                item = QListWidgetItem(item_text)
                item.setData(Qt.UserRole, name)
                self.session_list.addItem(item)

    def remove_selected_sessions(self):
        selected_items = self.session_list.selectedItems()

        if not selected_items:
            QMessageBox.warning(self, "No Selection", "Please select at least one session to remove.")
            return

        session_names = [item.data(Qt.UserRole) for item in selected_items]

        confirm = QMessageBox.question(
            self,
            "Confirm Deletion",
            f"Are you sure you want to remove {len(session_names)} session(s)?",
            QMessageBox.Yes | QMessageBox.No
        )

        if confirm != QMessageBox.Yes:
            return

        try:
            with open(self.config_path, "r") as f:
                config_data = json.load(f)

            sessions_dict = config_data.get("sessions", {})
            removed_count = 0

            for name in session_names:
                if name in sessions_dict:
                    del sessions_dict[name]
                    removed_count += 1

            with open(self.config_path, "w") as f:
                json.dump(config_data, f, indent=4)

            QMessageBox.information(
                self,
                "Removed",
                f"{removed_count} session(s) removed successfully."
            )

            self.accept()

        except Exception as e:
            QMessageBox.critical(self, "Error", f"Failed to remove sessions:\n{e}")

    def _style(self):
        self.setStyleSheet("""
            QDialog {
                background-color: #1e1f22;
                color: #ffffff;
                border-radius: 12px;
                font-family: 'Segoe UI', sans-serif;
            }

            QLineEdit {
                background-color: #2a2d31;
                color: #f0f0f0;
                border: 1px solid #50555b;
                padding: 10px 14px;
                font-size: 12pt;
                border-radius: 8px;
            }

            QListWidget {
                background-color: #2a2d31;
                border: 1px solid #50555b;
                font-size: 12pt;
                color: #f0f0f0;
                border-radius: 8px;
            }

            QListWidget::item:selected {
                background-color: #5865f2;
                color: white;
            }

            QPushButton {
                padding: 14px;
                background-color: #5865f2;
                color: white;
                font-size: 12pt;
                font-weight: bold;
                border: none;
                border-radius: 8px;
            }

            QPushButton:hover {
                background-color: #4752c4;
            }
        """)
