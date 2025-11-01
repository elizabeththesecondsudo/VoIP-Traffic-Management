import sys
import asyncio
from PyQt5.QtWidgets import QApplication
from qasync import QEventLoop
from MainWindow import MainWindow
from BackendBridge import BackendBridge


def main():
    app = QApplication(sys.argv)
    loop = QEventLoop(app)
    asyncio.set_event_loop(loop)

    window = MainWindow()
    window.loop = loop

    bridge = BackendBridge()
    bridge.connected.connect(window.update_connection_status)
    bridge.session_init.connect(window.add_session)
    bridge.session_end.connect(window.mark_session_inactive)
    bridge.talking.connect(window.set_source_talking)
    bridge.qos_update.connect(window.update_qos)
    bridge.source_disconnected.connect(window.mark_source_disconnected)
    window.bridge = bridge

    loop.create_task(bridge.listen())

    window.show()

    with loop:
        loop.run_forever()


if __name__ == "__main__":
    main()
