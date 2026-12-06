# Synthesizer Project

A C++ synthesizer using SDL3 with a Python GUI.

## C++ Setup (SDL3)

If you encounter the `SDL3/SDL.h: file not found` error, install SDL3 using Homebrew:

```bash
brew install sdl3
```

Compile the C++ program from the main project directory:

```bash
g++ -std=c++17 main.cpp -o synthproj $(pkg-config --cflags --libs sdl3)
```

Run the compiled synthesizer:

```bash
./synthproj
```

## Python Virtual Environment

Make sure Python 3 is installed.

Create a virtual environment from the main project directory:

```bash
python3 -m venv synth_env
```

Activate the environment:

**macOS / Linux:**
```bash
source synth_env/bin/activate
```

**Windows (PowerShell):**
```powershell
.\synth_env\Scripts\Activate.ps1
```

Install the required Python packages:

```bash
pip install -r requirements.txt
```

## Running the GUI

After activating the virtual environment, launch the Python GUI:

```bash
python gui.py
```

The GUI automatically launches the C++ synthesizer.