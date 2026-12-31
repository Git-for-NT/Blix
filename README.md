# Blix (Tetris Clone)

A classic Tetris implementation for Windows using C++17, with keyboard and Xbox controller support, and a choice of text or graphical renderer at startup.

## Building the Project

### Prerequisites
- Visual Studio 2022 (or compatible C++ compiler with C++17 support)
- Windows 10 or higher

### Build Instructions

#### Option 1: Developer Command Prompt (easiest)
Open **Developer Command Prompt for VS 2022** from the Start menu, then:
```cmd
cd "c:\Kiro Dev\Blix"
msbuild TetrisGame.sln /p:Configuration=Release /p:Platform=x64
```

#### Option 2: Full MSBuild path
```cmd
"C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe" TetrisGame.sln /p:Configuration=Release /p:Platform=x64
```

#### Option 3: CMake
```cmd
build.bat
```

### Running the Game
```cmd
bin\Release\TetrisGame.exe
```
On launch you will be asked to press **1** (text/console) or **2** (graphical/GDI window).

---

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

---

## Scaling the GDI Window

The graphical renderer is driven by a single tile-size parameter. To change the window size, edit one line in `TetrisApplication.cpp`:

```cpp
renderer = std::make_unique<GdiRenderer>(36);  // default — ~620×800 px
// renderer = std::make_unique<GdiRenderer>(28);  // smaller — ~500×650 px
// renderer = std::make_unique<GdiRenderer>(48);  // larger  — ~810×1050 px
```

---

## Architecture

The codebase is split into three strict layers with no cross-layer dependencies:

```
┌─────────────────────────────────────────────────┐
│  Game Logic Layer  (TetrisGame)                 │
│  • State machine, physics, scoring              │
│  • Calls buildSnapshot() each frame             │
│  • Never touches any renderer directly          │
└───────────────────┬─────────────────────────────┘
                    │  GameSnapshot (plain data)
┌───────────────────▼─────────────────────────────┐
│  Data Layer  (GameSnapshot)                     │
│  • Pure value struct — no game-object refs      │
│  • Board grid, active piece, HUD values,        │
│    screen mode (Menu/Playing/Paused/GameOver)   │
└───────────────────┬─────────────────────────────┘
                    │  IRenderer::render(snapshot)
┌───────────────────▼─────────────────────────────┐
│  Render Layer  (IRenderer)                      │
│  • ConsoleRenderer — Windows Console API        │
│  • GdiRenderer     — Win32 window + GDI         │
│  • Adding a new renderer = implement 2 methods  │
└─────────────────────────────────────────────────┘
```

**Key properties:**
- Game logic is completely renderer-agnostic — it never calls `clear()`, `blit()`, or anything display-related
- Renderers never reach into game-logic objects (`GameBoard`, `Tetromino`, `ScoreSystem`)
- `GameSnapshot` is the only contract between the two layers
- Adding a new renderer (SDL, Direct2D, etc.) requires implementing `render(snapshot)` and `present()` only

---

## Project Structure

```
Blix/
├── src/
│   ├── main.cpp                      # Entry point
│   ├── TetrisApplication.h/.cpp      # App setup, renderer selection, DI wiring
│   │
│   ├── — Game Logic Layer ——————————————————————
│   ├── TetrisGame.h/.cpp             # Game loop, state machine, buildSnapshot()
│   ├── GameBoard.h/.cpp              # 10×20 board grid, line clearing
│   ├── Tetromino.h/.cpp              # Piece shapes and rotation data
│   ├── TetrominoManager.h/.cpp       # 7-bag randomizer, movement, wall kicks
│   ├── ScoreSystem.h/.cpp            # Scoring, level progression, drop speed
│   │
│   ├── — Data Layer —————————————————————————————
│   ├── GameSnapshot.h                # Plain data struct passed to renderers
│   │
│   ├── — Render Layer ———————————————————————————
│   ├── IRenderer.h                   # Interface: render(snapshot) + present()
│   ├── ConsoleRenderer.h/.cpp        # Text renderer (Windows Console API)
│   ├── GdiRenderer.h/.cpp            # Graphical renderer (Win32 + GDI)
│   │
│   ├── — Input ——————————————————————————————————
│   ├── IInputHandler.h               # Input interface
│   ├── WindowsInputHandler.h/.cpp    # Keyboard via GetAsyncKeyState
│   ├── ControllerInputHandler.h/.cpp # Xbox controller via XInput
│   ├── CombinedInputHandler.h        # ORs multiple input sources
│   │
│   ├── — Config —————————————————————————————————
│   ├── IConfigManager.h              # Config interface
│   ├── FileConfigManager.h/.cpp      # INI file, high score persistence
│   └── Constants.h                   # Board dimensions, timing constants
│
├── TetrisGame.sln / .vcxproj
├── CMakeLists.txt
├── build.bat
├── tetris_config.ini                 # Persisted high score (runtime-generated)
└── README.md
```

---

## Development Status

### ✅ Completed

- All 7 tetromino pieces (I O T S Z J L) with 4 rotation states
- 10×20 board with collision detection, line clearing, game-over detection
- 7-bag randomizer for fair piece distribution
- Simplified SRS wall kicks (5 offset candidates per rotation attempt)
- Keyboard input (arrow keys, Space, Escape, Enter, P) with edge detection
- Xbox controller input via XInput with auto-reconnect
- Simultaneous multi-device input (CombinedInputHandler)
- Console renderer — Unicode box-drawing borders, HUD, next-piece preview
- GDI graphical renderer — colored 3D-bevel tiles, scaleable window size
- Startup renderer selection (press 1 or 2)
- Scoring: 1=100, 2=300, 3=500, 4=800 (× level), soft/hard drop bonuses
- Level progression (every 10 lines), drop speed scaling (1000ms → 50ms)
- Pause / game-over / menu screens with high score display
- High score persistence (saved to `tetris_config.ini` on game over)
- Clean three-layer architecture: logic → snapshot → renderer
- Scaleable GDI layout (one tile-size parameter drives entire window)
- Application setup: console sizing, cursor hiding, Ctrl+C handling

### 🔲 Up Next

- **Ghost piece** — shadow showing where the active piece will land *(in progress)*
- **Colored console blocks** — `SetConsoleTextAttribute` per piece type
- **Hold piece** — store and swap the current piece (H key / controller button)
- **Line clear animation** — brief flash before rows collapse
- **Sound effects** — `PlaySound`/`Beep` on lock, line clear, level up, game over
- **High score leaderboard** — top 5 scores with initials instead of single best
