# Blix (Tetris Clone)

A classic Tetris implementation for Windows using C++17, with keyboard and Xbox controller support.

## Building the Project

### Prerequisites
- Visual Studio 2022 (or compatible C++ compiler with C++17 support)
- Windows 10 or higher

### Build Instructions

#### Option 1: Using Visual Studio (Recommended)
1. Open `TetrisGame.sln` in Visual Studio
2. Select Release configuration (or Debug for debugging)
3. Build the solution (Ctrl+Shift+B or Build > Build Solution)
4. The executable will be in `bin/Release/TetrisGame.exe`

#### Option 2: Using MSBuild from Command Line
```cmd
msbuild TetrisGame.sln /p:Configuration=Release /p:Platform=x64
```

#### Option 3: Using CMake (if installed)
```cmd
build.bat
```

### Running the Game

```cmd
bin\Release\TetrisGame.exe
```

## Controls

| Action      | Keyboard          | Controller        |
|-------------|-------------------|-------------------|
| Move Left   | ← Arrow           | D-Pad Left        |
| Move Right  | → Arrow           | D-Pad Right       |
| Soft Drop   | ↓ Arrow (hold)    | D-Pad Down (hold) |
| Rotate      | ↑ Arrow           | D-Pad Up / A      |
| Hard Drop   | Space             | B                 |
| Pause       | Escape / P        | Start             |
| Quit        | Escape (menu)     | Back              |
| Confirm     | Enter / Space     | Start             |

## Project Structure

```
Blix/
├── src/
│   ├── main.cpp                    # Entry point
│   ├── TetrisApplication.h/.cpp    # App setup (console, input wiring)
│   ├── TetrisGame.h/.cpp           # Core game loop and state machine
│   ├── GameBoard.h/.cpp            # 10×20 board grid and line clearing
│   ├── Tetromino.h/.cpp            # Piece shapes and rotation data
│   ├── TetrominoManager.h/.cpp     # 7-bag randomizer and piece movement
│   ├── ScoreSystem.h/.cpp          # Scoring, level progression, drop speed
│   ├── ConsoleRenderer.h/.cpp      # Console rendering (board, HUD, overlays)
│   ├── WindowsInputHandler.h/.cpp  # Keyboard input (GetAsyncKeyState)
│   ├── ControllerInputHandler.h/.cpp # XInput controller support
│   ├── CombinedInputHandler.h      # Aggregates multiple input sources
│   ├── FileConfigManager.h/.cpp    # INI file config and high score persistence
│   ├── IInputHandler.h             # Input interface
│   ├── IRenderer.h                 # Renderer interface
│   ├── IConfigManager.h            # Config interface
│   └── Constants.h                 # Game-wide constants
├── CMakeLists.txt
├── TetrisGame.sln / .vcxproj
├── build.bat
├── tetris_config.ini               # Persisted high score
└── README.md
```

## Development Status

### ✅ Completed

- **Tetromino system** — All 7 standard pieces (I, O, T, S, Z, J, L) with all 4 rotation states
- **Game board** — 10×20 grid, collision detection, line clearing with compact-downward algorithm, game-over detection
- **7-bag randomizer** — Fair piece distribution using a shuffled bag that refills when empty
- **Wall kick rotation** — Simplified SRS-style kicks: tries up to 5 offset candidates before rejecting a rotation
- **Keyboard input** — Full action mapping via `GetAsyncKeyState`, with edge detection (wasJustPressed vs. isHeld) for all actions
- **Controller input** — Full XInput support with auto-reconnect; maps all game actions to controller buttons
- **Multi-device input** — `CombinedInputHandler` ORs keyboard and controller simultaneously
- **Console renderer** — Unicode box-drawing borders, per-piece-type characters, flicker-free cursor repositioning
- **HUD** — Score, level, and lines cleared displayed in a side panel
- **Next-piece preview** — 4×4 grid in the side panel showing the upcoming piece
- **Pause overlay** — Drawn directly over the board, board remains visible behind it
- **Game over screen** — Shows final score, high score (with new-record marker), and navigation hints
- **Main menu** — Displays title, current high score, and key bindings
- **Scoring system** — Standard Tetris line scoring (100/300/500/800 × level), soft-drop +1/cell, hard-drop +2/row
- **Level progression** — Level increases every 10 lines cleared
- **Drop speed scaling** — Starts at 1000ms/row (level 1), decreases by 50ms per level, floors at 50ms (level 19+)
- **High score persistence** — Saved to `tetris_config.ini` immediately on game over
- **Application layer** — Console resizing (80×30), cursor hiding, Ctrl+C / window-close signal handling

### 🔲 Not Yet Implemented

- **Ghost piece** — Shadow showing where the active piece will land
- **Colored blocks** — `colorForType` / `SetConsoleTextAttribute` integration (renderer currently uses letter characters)
- **Hold piece** — Store and swap the current piece
- **T-spin detection** — Bonus scoring for T-spin line clears
