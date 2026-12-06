import sys
import subprocess
from pathlib import Path 

from PySide6.QtWidgets import(
    QApplication, 
    QMainWindow,
    QWidget,
    QVBoxLayout,
    QHBoxLayout,
    QLabel,
    QPushButton,
    QComboBox,
) 

from PySide6.QtCore import Qt, QEvent

class SynthGUI(QMainWindow):
    def __init__(self):
        super().__init__()

        self.setWindowTitle("Synthesizer Project")
        self.setMinimumSize(650,450)

        # launch the C++ synthesizer 
        project_dir = Path(__file__).resolve().parent
        executable = project_dir / "synthproj"

        self.synth = subprocess.Popen(
                [str(executable)],
                cwd= str(project_dir),
                stdin = subprocess.PIPE, 
                text=True,
                bufsize = 1
                )

        self.held_keys = set()
        
        QApplication.instance().installEventFilter(self)

        # main window 
        central = QWidget()
        self.setCentralWidget(central)

        layout = QVBoxLayout(central)
        layout.setContentsMargins(35,30,35,30)
        layout.setSpacing(25)

        #title
        title = QLabel("SYNTHESIZER PROJECT")
        title.setAlignment(Qt.AlignmentFlag.AlignCenter)
        title.setStyleSheet("""
            font-size: 30px;
            font-weight: bold;
            letter-spacing: 5px;
            color:#80C99B;
        """)

        subtitle = QLabel("DIGITAL AUDIO SYNTHESIZER")
        subtitle.setAlignment(Qt.AlignmentFlag.AlignCenter)
        subtitle.setStyleSheet("""
            font-size: 11px;
            letter-spacing: 3px;
            color: #999999;
        """)

        layout.addWidget(title)
        layout.addWidget(subtitle)

        #waveform select
        wave_label = QLabel("WAVEFORM")
        wave_label.setAlignment(Qt.AlignmentFlag.AlignCenter)

        self.wave_select = QComboBox()
        self.wave_select.addItems(["Sine", "Square"])
        self.wave_select.setFixedWidth(180)
        self.wave_select.currentTextChanged.connect(
            self.change_wave
        )

        wave_layout = QHBoxLayout()
        wave_layout.addStretch()
        wave_layout.addWidget(self.wave_select)
        wave_layout.addStretch()

        layout.addWidget(wave_label)
        layout.addLayout(wave_layout)

        #displaying notes
        self.note_display = QLabel("CHOOSE YOUR NOTE")
        self.note_display.setAlignment(Qt.AlignmentFlag.AlignCenter)
        self.note_display.setStyleSheet("""
            font-size: 18px;
            font-weight: bold;
            color: #80C99B;
            padding: 15px;
        """) 

        layout.addWidget(self.note_display)

        #piano keys
        piano_layout = QHBoxLayout()

        piano_layout.setSpacing(12)

        notes = [
            ("A", "C", "C4 - 261.63 Hz"),
            ("S", "D", "D4 - 293.66 Hz"),
            ("D", "E", "E4 - 329.63 Hz"),
            ("F", "G", "G4 - 392.00 Hz"),
        ]

        for key, note, frequency in notes:
            button = QPushButton(
                f"{key}\n{frequency}"
            )

            button.setMinimumSize(115, 145)

            button.setStyleSheet("""
                QPushButton {
                    background-color: #E7E9E5;
                    color: #242824;
                    border: 2px solid #AAAAAA;
                    border-radius: 8px;
                    font-size: 19px;
                    font-weight: bold;
                }

                QPushButton:hover {
                    background-color: #B8DCC3;
                }

                QPushButton:pressed {
                    background-color: #80C99B;
                    border: 2px solid #80C99B;
                }
            """)

            button.pressed.connect(
                lambda n=note, k=key: self.play_note(n, k)
            )

            button.released.connect(
                self.stop_note
            )

            piano_layout.addWidget(button)

        layout.addLayout(piano_layout)

        #status 
        self.status = QLabel("READY")
        self.status.setAlignment(Qt.AlignmentFlag.AlignCenter)
        self.status.setStyleSheet("""
            color: #999999;
            font-size: 11px;
            letter-spacing: 2px;
        """)

        layout.addWidget(self.status)
        layout.addStretch()p

        #main style 

        self.setStyleSheet("""
            QMainWindow{
                background-color:#202522;
            }

             QLabel {
                color: #EEEEEE;
            }

            QComboBox {
                background-color: #353C37;
                color: white;
                border: 1px solid #80C99B;
                border-radius: 5px;
                padding: 8px;
                font-size: 13px;
            }

            QComboBox QAbstractItemView {
                background-color: #353C37;
                color: white;
                selection-background-color: #80C99B;
            }
        """)

        #sending command 
    def send_command(self, command):
        if self.synth.poll() is None:
            try:
                print("Sending command:", command)

                self.synth.stdin.write(command + "\n")
                self.synth.stdin.flush()

            except (BrokenPipeError, OSError) as e:
                print("Synthesizer error:", e)
                self.status.setText("SYNTHESIZER DISCONNECTED")
        else:
            print("Synthesizer is not running")

    def eventFilter(self, obj, event):

        notes = {
            Qt.Key.Key_A: ("A", "C"),
            Qt.Key.Key_S: ("S", "D"),
            Qt.Key.Key_D: ("D", "E"),
            Qt.Key.Key_F: ("F", "G")
        }

        #key pressed
        if event.type() == QEvent.Type.KeyPress:
            key = event.key()

            if key in notes and not event.isAutoRepeat():
                if key not in self.held_keys:
                    self.held_keys.add(key)
                    note = notes[key][1]
                    piano_key = notes[key][0]
                    self.play_note(note, piano_key)

                return True

        # Key released
        elif event.type() == QEvent.Type.KeyRelease:
            key = event.key()

            if key in notes and not event.isAutoRepeat():
                self.held_keys.discard(key)
                self.stop_note()
                return True

        return super().eventFilter(obj, event)
            
    def play_note(self, note, key=None):
        self.send_command(f"NOTE {note}")
        self.note_display.setText(f"PLAYING {key if key else note}")
        self.status.setText("SYNTHESIZER IS PLAYING")

    def stop_note(self):
        self.send_command("STOP")
        self.note_display.setText("SELECT YOUR NOTE")
        self.status.setText("READY")

    def change_wave(self,waveform):
        self.send_command(f"WAVE {waveform.upper()}")

    def closeEvent(self,event):
        self.send_command("QUIT")
        try:
            self.synth.wait(timeout=3)
        except subprocess.TimeoutExpired:
            self.synth.terminate()

        event.accept()

if __name__ == "__main__":
    app= QApplication(sys.argv)
    window= SynthGUI()
    window.show()
    sys.exit(app.exec())





