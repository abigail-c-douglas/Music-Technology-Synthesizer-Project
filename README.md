If getting 'SDL3/SDL.h' file not found error:

`
brew install sdl3
`

Compiler that worked on my computer:
`
g++ -std=c++17 main.cpp -o synthproj $(pkg-config --cflags --libs sdl3)
`

Then after compiling, run in terminal: 
`
./synthproj
`

# VIRTUAL ENVIRONMENT

## 1. Set Up the Python Environment

Make sure Python 3 is installed.

From the main project directory, create a virtual environment:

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
eeg_env\Scripts\Activate.ps1
```

Install the project requirements:

```bash
pip install -r requirements.txt
```