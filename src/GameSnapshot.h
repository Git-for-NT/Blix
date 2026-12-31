#pragma once
#include "Tetromino.h"
#include "Constants.h"
#include <array>
#include <optional>

// ---------------------------------------------------------------------------
// GameSnapshot
//
// A plain-data value type that captures everything the renderer needs for one
// frame.  It is built by TetrisGame::buildSnapshot() and consumed by
// IRenderer::render().
//
// No game-logic objects are referenced here — just primitives and enums.
// This decouples the render layer completely from the game logic layer:
// the renderer never touches GameBoard, Tetromino, or ScoreSystem directly.
// ---------------------------------------------------------------------------

// Which screen the renderer should show this frame.
enum class RenderScreen {
    Menu,
    Playing,
    Paused,      // board visible, pause overlay drawn on top
    GameOver     // board visible, game-over overlay drawn on top
};

struct GameSnapshot {
    // ------------------------------------------------------------------ //
    //  Screen mode
    // ------------------------------------------------------------------ //
    RenderScreen screen = RenderScreen::Menu;

    // ------------------------------------------------------------------ //
    //  Board  (only meaningful when screen != Menu)
    // ------------------------------------------------------------------ //

    // Each cell: nullopt = empty, has_value = occupied by that piece type.
    using BoardGrid = std::array<
                          std::array<std::optional<TetrominoType>,
                                     Constants::BOARD_WIDTH>,
                          Constants::BOARD_HEIGHT>;
    BoardGrid board{};

    // ------------------------------------------------------------------ //
    //  Active piece  (nullopt when no piece is in play)
    // ------------------------------------------------------------------ //
    struct ActivePiece {
        TetrominoType            type;
        std::array<Position, 4>  blocks;  // absolute board coordinates
    };
    std::optional<ActivePiece> activePiece;

    // ------------------------------------------------------------------ //
    //  Ghost piece  — where the active piece would land if hard-dropped.
    //  nullopt when there is no active piece (menu, game over).
    //  The type matches activePiece->type so renderers can tint it.
    // ------------------------------------------------------------------ //
    struct GhostPiece {
        TetrominoType            type;
        std::array<Position, 4>  blocks;  // absolute board coordinates
    };
    std::optional<GhostPiece> ghostPiece;

    // ------------------------------------------------------------------ //
    //  HUD
    // ------------------------------------------------------------------ //
    int           score        = 0;
    int           level        = 1;
    int           linesCleared = 0;
    int           highScore    = 0;
    TetrominoType nextPiece    = TetrominoType::I;
};
