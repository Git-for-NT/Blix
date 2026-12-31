#pragma once
#include "GameSnapshot.h"

// ---------------------------------------------------------------------------
// IRenderer
//
// Abstract interface for all rendering backends (console, GDI, test stubs).
//
// Design contract:
//   - render(snapshot)  — draw one complete frame from the snapshot.
//                         The renderer owns all internal clear / compose logic.
//   - present()         — flush / blit the finished frame to the display.
//
// The renderer never reaches into game-logic objects (GameBoard, Tetromino,
// ScoreSystem).  All data it needs arrives via the GameSnapshot value type.
// ---------------------------------------------------------------------------
class IRenderer {
public:
    virtual ~IRenderer() = default;

    // Draw a complete frame described by snapshot.
    // Called once per game-loop iteration before present().
    virtual void render(const GameSnapshot& snapshot) = 0;

    // Flush the finished frame to the display (swap buffers, blit, etc.).
    // Called once per game-loop iteration after render().
    virtual void present() = 0;
};
