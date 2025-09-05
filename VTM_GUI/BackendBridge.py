import asyncio
import json
import websockets
import logging


class BackendBridge:
    def __init__(self, window):
        self.window = window
        self.websocket = None
        self._connected = False

    async def listen(self):
        uri = "ws://localhost:8080"
        while True:
            try:
                logging.debug(f"Trying to connect to {uri}")
                async with websockets.connect(uri) as ws:
                    self.websocket = ws
                    self._connected = True
                    self.window.update_connection_status(True)
                    logging.debug("✅ Connected to backend")
                    task = asyncio.create_task(self._ping_forever(ws))

                    while True:
                        raw = await ws.recv()
                        await self.handle_message(raw)

            except Exception as e:
                logging.debug(f"❌ WebSocket error: {e}")
                self.window.update_connection_status(False)
                await asyncio.sleep(2)

    async def handle_message(self, raw):
        try:
            data = json.loads(raw)
            logging.debug(f"📩 Received message: {data}")
            msg_type = data.get("type")

            if msg_type == "session_init":
                self.window.add_session(data)
            elif msg_type == "session_end":
                self.window.mark_session_inactive(data["session_id"])
            elif msg_type == "talking":
                self.window.set_source_talking(data["session_id"], data["source"])
            elif msg_type == "qos_update":
                self.window.update_qos(
                    session_id=data["session_id"],
                    source=data["source"],
                    packet_loss=data["packet_loss"],
                    jitter=data["jitter"]
                )
            elif msg_type == "disconnected":
                self.window.mark_source_disconnected(
                    session_id=data["session_id"],
                    source=data["source"]
                )
            else:
                logging.debug(f"⚠️ Unknown message type: {msg_type}")

            await self._send_ack()

        except Exception as e:
            logging.debug(f"❌ Error: {e}")
            await self._send_error(str(e))

    async def send_json(self, payload):
        if not self.websocket:
            logging.error("❌ Cannot send: WebSocket is not connected.")
            return
        try:
            message = json.dumps(payload)
            logging.debug(f"📤 Sending JSON: {message}")
            await self.websocket.send(message)
            logging.debug("✅ Sent successfully")
        except Exception as e:
            logging.exception(f"❌ Failed to send message: {e}")

    async def _send_ack(self):
        await self.send_json({"type": "ack"})

    async def _send_error(self, reason):
        await self.send_json({"type": "error", "reason": reason})

    def is_connected(self):
        return self._connected and self.websocket is not None

    @staticmethod
    async def _ping_forever(ws):
        while True:
            try:
                await ws.ping()
                await asyncio.sleep(10)
            except Exception as e:
                logging.debug(e)
                break
