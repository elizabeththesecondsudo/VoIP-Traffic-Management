import asyncio
import json
import logging
import os
import uuid

from PyQt5.QtWidgets import (
    QMainWindow, QWidget, QVBoxLayout, QLabel,
    QPushButton, QListWidget, QMessageBox, QGroupBox, QHBoxLayout, QListWidgetItem,
    QDesktopWidget, QDialog
)
from PyQt5.QtCore import Qt
from SessionWindow import SessionWindow
from ConfigEditorDialog import ConfigEditorDialog
from SessionConfigDialog import SessionConfigDialog


class MainWindow(QMainWindow):
    def __init__(self):
        super().__init__()
        self.bridge = None
        self.loop = None
        self.setWindowTitle("🎧 VoIP Live Monitor")
        self.resize(QDesktopWidget().availableGeometry().width(),
                    QDesktopWidget().availableGeometry().height())

        self.sessions = {}
        self.session_windows = {}

        # --- Header: Title and connection status ---
        self.app_title = QLabel("🎧 VoIP Traffic Management")
        self.app_title.setObjectName("app_title")
        self.app_title.setAlignment(Qt.AlignCenter)

        self.connection_status = QLabel("🔌 Connecting...")
        self.connection_status.setObjectName("connection_status")

        # --- Session List ---
        self.session_list = QListWidget()
        self.open_button = QPushButton("📂 Open Selected Session")
        self.open_button.clicked.connect(self.open_selected_session)
        self.refresh_button = QPushButton("🔄 Refresh")
        self.refresh_button.clicked.connect(self.refresh_sessions)
        self.session_list.setContextMenuPolicy(Qt.CustomContextMenu)
        self.session_list.customContextMenuRequested.connect(self.open_session_context_menu)

        button_row = QHBoxLayout()
        button_row.addWidget(self.open_button)
        button_row.addWidget(self.refresh_button)

        self.settings_button = QPushButton("⚙️ Settings")
        self.settings_button.clicked.connect(self.open_config_editor)
        button_row.addWidget(self.settings_button)

        self.add_session_button = QPushButton("➕ Add Session")
        self.add_session_button.clicked.connect(self.open_new_session_dialog)

        self.remove_session_button = QPushButton("➖ Remove Session")
        self.remove_session_button.clicked.connect(self.remove_selected_session)

        button_row.addWidget(self.add_session_button)
        button_row.addWidget(self.remove_session_button)

        session_group = QGroupBox("📡 Active Sessions")
        session_layout = QVBoxLayout()
        session_layout.addWidget(self.session_list)
        session_layout.addLayout(button_row)
        session_group.setLayout(session_layout)

        # --- Layout ---
        layout = QVBoxLayout()
        layout.setContentsMargins(24, 16, 24, 16)
        layout.setSpacing(16)
        layout.addWidget(self.app_title)
        layout.addWidget(self.connection_status)
        layout.addWidget(session_group)

        container = QWidget()
        container.setLayout(layout)
        self.setCentralWidget(container)

        self._style()

    # ---------------------------------------------------------------------
    # Backend-driven events
    # ---------------------------------------------------------------------
    def add_session(self, session_info):
        session_id = session_info.get("session_id")
        if session_id and session_id not in self.sessions:
            self.sessions[session_id] = session_info
            item = QListWidgetItem(session_id)
            item.setData(Qt.UserRole, session_info)
            self.session_list.addItem(item)
            print(f"🆕 New session: {session_id}")

    def open_selected_session(self):
        selected = self.session_list.currentItem()
        if not selected:
            QMessageBox.warning(self, "No Selection", "Please select a session to open.")
            return

        session_id = selected.text().split(" –")[0]
        session_info = self.sessions.get(session_id)

        if not session_info:
            self.show_session_not_found_popup(session_id)
            return

        if "end_time" in session_info:
            self.show_session_ended_popup(session_id)
            return

        window = self.session_windows.get(session_id)

        if window:
            if not window.isVisible():
                window.showNormal()
            window.raise_()
            window.activateWindow()
            print(f"♻️ Reopened existing SessionWindow for {session_id}")
        else:
            try:
                window = SessionWindow(session_info, parent=self)
                self.session_windows[session_id] = window
                window.show()
                print(f"🆕 Created new SessionWindow for {session_id}")
            except Exception as e:
                QMessageBox.critical(self, "Error", f"Failed to open session:\n{e}")

    def unregister_session_window(self, session_id):
        if session_id in self.session_windows:
            del self.session_windows[session_id]

    def refresh_sessions(self):
        """Refresh session list, marking inactive ones and cleaning up closed windows."""
        print("🔄 Refreshing sessions...")

        to_remove = []

        for session_id, session_info in list(self.sessions.items()):
            window = self.session_windows.get(session_id)
            ended = False

            # Check if ended in window or data
            if (window and getattr(window, "is_ended", False)) or session_info.get("end_time"):
                ended = True

            if ended:
                self._update_session_list_item(session_id, inactive=True)
                to_remove.append(session_id)

        for session_id in to_remove:
            # Close window and unregister
            if session_id in self.session_windows:
                self.session_windows[session_id].close()
                self.unregister_session_window(session_id)

            # Remove from sessions dictionary
            self.sessions.pop(session_id, None)

            # ❌ Remove from QListWidget
            for i in range(self.session_list.count()):
                item = self.session_list.item(i)
                if item and item.text().startswith(session_id):
                    self.session_list.takeItem(i)
                    break

        self.session_list.update()
        print(f"✅ Refreshed {len(to_remove)} inactive sessions.")

    def update_connection_status(self, connected: bool):
        # Styled as a pill badge to match stylesheet
        if connected:
            self.connection_status.setText("🟢 Connected")
            self.connection_status.setStyleSheet(
                "font-size: 13pt; padding: 8px; font-weight: 600; "
                "border-radius: 12px; color: white; background-color: #43b581;"
            )
        else:
            self.connection_status.setText("🔴 Disconnected")
            self.connection_status.setStyleSheet(
                "font-size: 13pt; padding: 8px; font-weight: 600; "
                "border-radius: 12px; color: white; background-color: #a63232;"
            )

    def set_source_talking(self, session_id, source_ip_port):
        window = self.session_windows.get(session_id)
        if window:
            window.update_source_status(source_ip_port, status="talking", packet_loss=None, jitter=None)

    def update_qos(self, session_id, source, packet_loss, jitter):
        window = self.session_windows.get(session_id)
        if window:
            window.update_source_status(source, status=None, packet_loss=packet_loss, jitter=jitter)

    def mark_source_disconnected(self, session_id, source):
        window = self.session_windows.get(session_id)
        if window:
            window.remove_source(source)

    def mark_session_inactive(self, session_id: str):
        window = self.session_windows.get(session_id)

        if window:
            try:
                if window.isVisible():
                    window.is_ended = True
                    window.update_status_bar()
                    window.close()
                self.unregister_session_window(session_id)
                print(f"🧹 Closed and unregistered session window: {session_id}")
            except RuntimeError as e:
                print(f"[ERROR] Failed to close or unregister window for {session_id}: {e}")

        if session_id in self.sessions:
            self.sessions[session_id]["end_time"] = "now"

        for i in range(self.session_list.count()):
            item = self.session_list.item(i)
            if not item:
                continue
            if item.text().startswith(session_id):
                item.setText(f"{session_id} – 🔴 Inactive")
                item.setForeground(Qt.red)
                break

        print(f"🔴 Marked session {session_id} as inactive")

    # ---------------------------------------------------------------------
    # Dialogs / menus
    # ---------------------------------------------------------------------
    def show_session_ended_popup(self, session_id: str):
        msg = QMessageBox(self)
        msg.setWindowTitle("🔒 Session Ended")
        msg.setIcon(QMessageBox.Information)
        msg.setText(f"The session {session_id} has already ended.")
        msg.setInformativeText("Ended sessions cannot be reopened.")
        msg.setStandardButtons(QMessageBox.Ok)
        msg.exec_()

    def show_session_not_found_popup(self, session_id: str):
        msg = QMessageBox(self)
        msg.setWindowTitle("🛑 Session Not Found")
        msg.setIcon(QMessageBox.Critical)
        msg.setText(f"The session with ID:\n\n{session_id}\n\nis no longer available.")
        msg.setInformativeText("It may have ended or been removed.")
        msg.setStandardButtons(QMessageBox.Ok)
        msg.exec_()

    def open_config_editor(self):
        dialog = ConfigEditorDialog(self)
        result = dialog.exec_()

        if result:
            logging.info("🔧 Config dialog confirmed. Sending config_reload.")

            if (self.bridge and self.bridge.is_connected()
                    and self.loop and not self.loop.is_closed()):
                asyncio.run_coroutine_threadsafe(
                    self.bridge.send_json({"type": "config_reload"}),
                    self.loop
                )
            else:
                logging.error("❌ Cannot send: WebSocket not connected or loop closed")

    def open_session_context_menu(self, position):
        item = self.session_list.itemAt(position)
        if not item:
            return

        session_id = item.text().split(" –")[0]
        session_info = self.sessions.get(session_id)
        if not session_info:
            return

        from PyQt5.QtWidgets import QMenu, QAction

        menu = QMenu()

        for source_label in ("sourceA", "sourceB"):
            source_data = session_info.get(source_label)
            if source_data:
                ip = source_data.get("ip", "UnknownIP")
                port = source_data.get("rtp_port", "UnknownPort")
                action_text = f"✏️ Edit {ip}:{port}"
                action = QAction(action_text, self)
                action.triggered.connect(lambda _, s=source_label: self.open_source_config(session_id, s))
                menu.addAction(action)

        menu.exec_(self.session_list.viewport().mapToGlobal(position))

    def edit_source_config(self, session_id, source_label, source_data):
        dialog = SessionConfigDialog(session_id, source_label, source_data, self)
        if dialog.exec_():
            updated = dialog.source_data
            if hasattr(self, "bridge") and self.bridge:
                from asyncio import create_task
                create_task(self.bridge.send_json({
                    "type": "session_config_update",
                    "session_id": session_id,
                    "source": source_label,
                    "data": updated
                }))

    def open_source_config(self, session_id, source_label):
        session_data = self.sessions.get(session_id)
        if not session_data or source_label not in session_data:
            QMessageBox.warning(self, "Missing Source", f"{source_label} not found in session {session_id}")
            return

        dialog = SessionConfigDialog(session_id, source_label, session_data[source_label], parent=self)
        if dialog.exec_():
            session_data[source_label] = dialog.source_data

            if self.bridge and self.bridge.is_connected() and self.loop and not self.loop.is_closed():
                asyncio.run_coroutine_threadsafe(
                    self.bridge.send_json({
                        "type": "session_config_update",
                        "session_id": session_id,
                        "source": source_label,
                        "data": dialog.source_data
                    }),
                    self.loop
                )
            else:
                logging.error("❌ Cannot send: WebSocket not connected or loop closed")

    def open_new_session_dialog(self):
        from NewSessionDialog import NewSessionDialog
        from RemoveSessionDialog import RemoveSessionDialog

        dialog = NewSessionDialog(self)

        if not dialog.exec_():
            return

        new_session_data = dialog.formatted_session
        config_path = "C:/Users/ofek/yd-project/VTM_engine/Rules.json"

        try:
            if os.path.exists(config_path):
                with open(config_path, "r") as f:
                    config_data = json.load(f)
            else:
                config_data = {}
        except Exception as e:
            QMessageBox.critical(self, "Error", f"Failed to load config file:\n{e}")
            return

        if "sessions" not in config_data:
            config_data["sessions"] = {}

        session_name = f"session_{uuid.uuid4()}"
        config_data["sessions"][session_name] = new_session_data

        try:
            with open(config_path, "w") as f:
                json.dump(config_data, f, indent=4)
        except Exception as e:
            QMessageBox.critical(self, "Error", f"Failed to save config:\n{e}")
            return

        if self.bridge and self.bridge.is_connected() and self.loop and not self.loop.is_closed():
            asyncio.run_coroutine_threadsafe(
                self.bridge.send_json({"type": "config_reload"}),
                self.loop
            )
        else:
            logging.error("❌ Cannot send: WebSocket not connected or loop closed")

        QMessageBox.information(
            self, "Session Added",
            f"Session '{session_name}' added to config file.\nIt will appear when activated."
        )

        for widget in self.findChildren(QDialog):
            if isinstance(widget, RemoveSessionDialog):
                widget.load_sessions()

        for widget in self.findChildren(QDialog):
            if isinstance(widget, RemoveSessionDialog):
                widget.load_sessions()

    def remove_selected_session(self):
        from RemoveSessionDialog import RemoveSessionDialog
        dialog = RemoveSessionDialog(self)

        result = dialog.exec_()

        if result:
            if (self.bridge and hasattr(self.bridge, "is_connected")
                    and self.bridge.is_connected()
                    and self.loop and not self.loop.is_closed()):
                asyncio.run_coroutine_threadsafe(
                    self.bridge.send_json({"type": "config_reload"}),
                    self.loop
                )
            else:
                logging.error("❌ Cannot send: WebSocket not connected or loop closed")

            QMessageBox.information(self, "Session Updated", "Session removed and config reloaded.")

    # ---------------------------------------------------------------------
    # Helpers
    # ---------------------------------------------------------------------
    def _update_session_list_item(self, session_id, inactive=False):
        """Update a session’s UI label in the list."""
        for i in range(self.session_list.count()):
            item = self.session_list.item(i)
            if not item:
                continue
            if item.text().startswith(session_id):
                if inactive:
                    item.setText(f"{session_id} – 🔴 Inactive")
                    item.setForeground(Qt.red)
                else:
                    item.setText(session_id)
                    item.setForeground(Qt.white)
                break

    def _style(self):
        self.setStyleSheet("""
            /* === GLOBAL === */
            QWidget {
                background: qradialgradient(cx:0.5, cy:0.35, radius: 1.1,
                                             fx:0.5, fy:0.3,
                                             stop:0 #2e3035, stop:1 #1b1d21);
                font-family: 'Segoe UI', sans-serif;
                font-size: 11pt;
                color: #e6e6e6;
            }

            /* === TITLE & STATUS === */
            QLabel#app_title {
                font-size: 32pt;
                font-weight: 900;
                color: #ffffff;
                padding-top: 40px;
                letter-spacing: 1px;
                qproperty-alignment: AlignHCenter;
                text-shadow: 0 0 24px rgba(88, 101, 242, 0.45);
            }

            QLabel#connection_status {
                font-size: 13pt;
                padding: 8px;
                font-weight: 600;
                border-radius: 8px;
                qproperty-alignment: AlignHCenter;
                color: #43b581;
                background-color: rgba(67, 181, 129, 0.08);
            }

            /* === GROUP BOX === */
            QGroupBox {
                background-color: #2b2f3a;
                border: 1px solid rgba(255,255,255,0.05);
                border-radius: 22px;
                padding: 30px;
                margin-top: 32px;
                margin-bottom: 16px;
                box-shadow: 0 10px 35px rgba(0, 0, 0, 0.55);
            }

            QGroupBox::title {
                subcontrol-origin: margin;
                subcontrol-position: top center;
                padding: 0 14px;
                font-size: 15pt;
                font-weight: bold;
                color: #7289da;
                text-transform: uppercase;
                letter-spacing: 1px;
            }

            /* === LIST === */
            QListWidget {
                background-color: #202225;
                color: #ffffff;
                border: 1px solid #3a3c43;
                padding: 10px;
                border-radius: 14px;
                font-size: 12pt;
                outline: none;
            }

            QListWidget::item {
                background: #2e3138;
                margin: 8px 0;
                padding: 16px 22px;
                border-radius: 12px;
                border: 1px solid #4f545c;
                transition: all 0.3s ease;
            }

            QListWidget::item:hover {
                background-color: #36393f;
                border: 1px solid #7289da;
                box-shadow: 0 0 10px rgba(114, 137, 218, 0.4);
            }

            QListWidget::item:selected {
                background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
                                            stop:0 #5865f2, stop:1 #7289da);
                color: white;
                font-weight: 600;
                border: 1px solid #99aab5;
                box-shadow: 0 0 18px rgba(88,101,242,0.5);
            }

            /* === BUTTONS === */
            QPushButton {
                padding: 14px 26px;
                min-width: 150px;
                background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
                                            stop:0 #5865f2, stop:1 #43b581);
                color: white;
                border: none;
                border-radius: 20px;
                font-weight: bold;
                font-size: 12.5pt;
                box-shadow: 0px 6px 18px rgba(0,0,0,0.5);
                transition: all 0.25s ease;
            }

            QPushButton:hover {
                background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
                                            stop:0 #6970f2, stop:1 #5cd88d);
                transform: scale(1.03);
                box-shadow: 0px 8px 24px rgba(114,137,218,0.45);
            }

            QPushButton:pressed {
                background-color: #4752c4;
                transform: scale(0.98);
                box-shadow: 0px 3px 8px rgba(0,0,0,0.4);
            }

            QPushButton:disabled {
                background: #3a3c43;
                color: #777;
                box-shadow: none;
            }

            /* === SCROLLBAR === */
            QScrollBar:vertical {
                border: none;
                background: #202225;
                width: 10px;
                margin: 15px 0 15px 0;
                border-radius: 5px;
            }
            QScrollBar::handle:vertical {
                background: #5865f2;
                min-height: 20px;
                border-radius: 5px;
            }
            QScrollBar::handle:vertical:hover {
                background: #7289da;
            }
            QScrollBar::add-line:vertical,
            QScrollBar::sub-line:vertical {
                height: 0;
            }

            /* === TOOLTIP === */
            QToolTip {
                background-color: #2b2f3a;
                color: #ffffff;
                border: 1px solid #5865f2;
                border-radius: 8px;
                padding: 6px;
                font-size: 10pt;
            }
        """)
