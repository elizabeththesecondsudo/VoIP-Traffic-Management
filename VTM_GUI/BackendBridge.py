import asyncio
import json
import websockets
import logging
from PyQt5.QtCore import QObject, pyqtSignal


class BackendBridge(QObject):
    # --- Signals (Qt-friendly communication to MainWindow) ---
    connected = pyqtSignal(bool)
    session_init = pyqtSignal(dict)
    session_end = pyqtSignal(str)
    talking = pyqtSignal(str, str)
    qos_update = pyqtSignal(str, str, float, float)
    source_disconnected = pyqtSignal(str, str)

    def __init__(self):
        super().__init__()
        self.websocket = None
        self._connected = False

        # --- Dispatch table for message types ---
        self.handlers = {
            "session_init": lambda data: self.session_init.emit(data),
            "session_end": lambda data: self.session_end.emit(data["session_id"]),
            "talking": lambda data: self.talking.emit(data["session_id"], data["source"]),
            "qos_update": lambda data: self.qos_update.emit(
                data["session_id"], data["source"], data["packet_loss"], data["jitter"]
            ),
            "disconnected": lambda data: self.source_disconnected.emit(
                data["session_id"], data["source"]
            ),
        }

    # ---------------------------------------------------------------------
    # Connection lifecycle
    # ---------------------------------------------------------------------
    async def listen(self):
        """Continuously try to connect to backend and receive messages."""
        uri = "ws://localhost:8080"

        while True:
            try:
                logging.debug(f"🔌 Trying to connect to {uri}")
                async with websockets.connect(uri) as ws:
                    self.websocket = ws
                    self._connected = True
                    self.connected.emit(True)
                    logging.debug("✅ Connected to backend")

                    # Start background ping
                    task = asyncio.create_task(self._ping_forever(ws))

                    # Main receive loop
                    async for raw in ws:
                        await self.handle_message(raw)

            except Exception as e:
                logging.warning(f"❌ WebSocket error: {e}")
                self._connected = False
                self.connected.emit(False)
                await asyncio.sleep(2)

    # ---------------------------------------------------------------------
    # Message handling
    # ---------------------------------------------------------------------
    async def handle_message(self, raw):
        """Dispatch incoming messages from the backend."""
        try:
            data = json.loads(raw)
            msg_type = data.get("type")

            handler = self.handlers.get(msg_type)
            if handler:
                handler(data)
            else:
                logging.debug(f"⚠️ Unknown message type: {msg_type}")

            await self._send_ack()

        except Exception as e:
            logging.debug(f"❌ Error handling message: {e}")
            await self._send_error(str(e))

    # ---------------------------------------------------------------------
    # Sending utilities
    # ---------------------------------------------------------------------
    async def send_json(self, payload):
        """Send a JSON message to backend."""
        if not self.websocket:
            logging.error("❌ Cannot send: WebSocket is not connected.")
            return
        try:
            msg = json.dumps(payload)
            logging.debug(f"📤 Sending JSON: {msg}")
            await self.websocket.send(msg)
            logging.debug("✅ Sent successfully")
        except Exception as e:
            logging.exception(f"❌ Failed to send message: {e}")

    async def _send_ack(self):
        await self.send_json({"type": "ack"})

    async def _send_error(self, reason):
        await self.send_json({"type": "error", "reason": reason})

    # ---------------------------------------------------------------------
    # Status helpers
    # ---------------------------------------------------------------------
    def is_connected(self):
        return self._connected and self.websocket is not None

    @staticmethod
    async def _ping_forever(ws):
        """Keep the WebSocket alive with periodic pings."""
        while True:
            try:
                await ws.ping()
                await asyncio.sleep(10)
            except Exception as e:
                logging.debug(f"Ping loop ended: {e}")
                break
