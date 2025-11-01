from PyQt5.QtWidgets import QDialog, QVBoxLayout
from PyQt5.QtCore import Qt
from matplotlib.backends.backend_qt5agg import FigureCanvasQTAgg as FigureCanvas
from matplotlib.figure import Figure


class QosGraphDialog(QDialog):
    def __init__(self, ip_port, jitter_list, loss_list, timestamps, parent=None):
        super().__init__(parent)
        self.setWindowTitle(f"📈 QoS Graph – {ip_port}")
        self.resize(800, 480)

        self._style()

        self.setWindowFlags(self.windowFlags() | Qt.WindowStaysOnTopHint)

        self.jitter_data = jitter_list
        self.loss_data = loss_list
        self.timestamps = timestamps

        self.figure = Figure(facecolor="#2f3136")
        self.jitter_ax = self.figure.add_subplot(2, 1, 1)
        self.loss_ax = self.figure.add_subplot(2, 1, 2)
        self.canvas = FigureCanvas(self.figure)

        layout = QVBoxLayout()
        layout.setContentsMargins(10, 10, 10, 10)
        layout.addWidget(self.canvas)
        self.setLayout(layout)

        self.redraw_graphs()

    def update_data(self, jitter_list, loss_list, timestamps):
        self.jitter_data = jitter_list
        self.loss_data = loss_list
        self.timestamps = timestamps
        self.redraw_graphs()

    def redraw_graphs(self):
        jitter_color = "#00d48f"
        loss_color = "#faa61a"
        background_color = "#2f3136"
        text_color = "#ffffff"

        self.jitter_ax.clear()
        self.loss_ax.clear()

        for ax in [self.jitter_ax, self.loss_ax]:
            ax.set_facecolor(background_color)
            ax.tick_params(colors=text_color)
            ax.spines['bottom'].set_color(text_color)
            ax.spines['top'].set_color(text_color)
            ax.spines['left'].set_color(text_color)
            ax.spines['right'].set_color(text_color)
            ax.title.set_color(text_color)
            ax.yaxis.label.set_color(text_color)
            ax.xaxis.label.set_color(text_color)
            ax.grid(True, linestyle='--', alpha=0.3, color='#bbbbbb')

        # Jitter graph
        self.jitter_ax.plot(
            self.timestamps, self.jitter_data,
            color=jitter_color, marker='o', linewidth=2.5, label="Jitter"
        )
        self.jitter_ax.set_title("Jitter Over Time")
        self.jitter_ax.set_ylabel("Jitter (ms)")
        self.jitter_ax.legend(loc="upper right", facecolor=background_color,
                              edgecolor='gray', labelcolor=text_color, fontsize=9)

        # Packet Loss graph
        self.loss_ax.plot(
            self.timestamps, self.loss_data,
            color=loss_color, marker='x', linewidth=2.5, label="Packet Loss"
        )
        self.loss_ax.set_title("Packet Loss Over Time")
        self.loss_ax.set_ylabel("Loss (%)")
        self.loss_ax.set_xlabel("Time")
        self.loss_ax.legend(loc="upper right", facecolor=background_color,
                            edgecolor='gray', labelcolor=text_color, fontsize=9)

        self.figure.tight_layout()
        self.canvas.draw()

    def _style(self):
        self.setStyleSheet("""
            QDialog {
                background-color: #2f3136;
                border-radius: 16px;
                border: 1px solid #4f545c;
            }
        """)
