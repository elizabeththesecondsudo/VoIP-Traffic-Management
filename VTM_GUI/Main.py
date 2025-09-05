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

    bridge = BackendBridge(window)
    window.bridge = bridge

    loop.create_task(bridge.listen())

    window.show()

    with loop:
        loop.run_forever()


if __name__ == "__main__":
    main()
