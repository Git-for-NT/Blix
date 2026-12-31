#pragma once
#include "GameBoard.h"
#include "TetrominoManager.h"
#include "ScoreSystem.h"
#include "IInputHandler.h"
#include "IConfigManager.h"
#include "IRenderer.h"
#include "GameSnapshot.h"
#include <chrono>

enum class GameState {
    Menu,
    Playing,
    Paused,
    GameOver
};

// ---------------------------------------------------------------------------
// TetrisGame — pure game-logic layer
//
// Responsibilities:
//   - Run the update/render loop at a fixed frame rate
//   - Drive the state machine (Menu → Playing → Paused → GameOver)
//   - Own the board, piece manager, and score system
//   - Produce a GameSnapshot each frame and hand it to IRenderer
//
// What TetrisGame does NOT do:
//   - Make any rendering decisions (clear, blit, colors, layout)
//   - Hold any display state
//   - Know anything about console or GDI
// ---------------------------------------------------------------------------
class TetrisGame {
public:
    explicit TetrisGame(IInputHandler&  inputHandler,
                        IConfigManager& configManager,
                        IRenderer&      renderer);

    void run();

    // Read-only accessors (useful for testing)
    GameState getState()      const { return state; }
    int       getScore()      const { return scoreSystem.getScore(); }
    int       getLevel()      const { return scoreSystem.getLevel(); }
    int       getLinesCleared()const{ return scoreSystem.getLinesCleared(); }
    int       getHighScore()  const { return highScore; }

private:
    // ------------------------------------------------------------------ //
    //  Dependencies  (all injected; owned by TetrisApplication)
    // ------------------------------------------------------------------ //
    IInputHandler&  input;
    IConfigManager& config;
    IRenderer&      renderer;

    // ------------------------------------------------------------------ //
    //  Game components
    // ------------------------------------------------------------------ //
    GameBoard        board;
    TetrominoManager pieceManager;
    ScoreSystem      scoreSystem;
    int              highScore;

    // ------------------------------------------------------------------ //
    //  State machine
    // ------------------------------------------------------------------ //
    GameState state;
    void transitionTo(GameState newState);

    // ------------------------------------------------------------------ //
    //  Drop timing
    // ------------------------------------------------------------------ //
    std::chrono::milliseconds             dropInterval;
    std::chrono::steady_clock::time_point lastDropTime;

    // ------------------------------------------------------------------ //
    //  Update helpers (one per state)
    // ------------------------------------------------------------------ //
    void update();
    void updateMenu();
    void updatePlaying();
    void updatePaused();
    void updateGameOver();

    // ------------------------------------------------------------------ //
    //  Snapshot builder  — the only bridge between logic and render layers
    // ------------------------------------------------------------------ //
    GameSnapshot buildSnapshot() const;

    // ------------------------------------------------------------------ //
    //  Piece lifecycle
    // ------------------------------------------------------------------ //
    void spawnPiece();
    void dropPiece();
    void lockPiece();

    // ------------------------------------------------------------------ //
    //  Scoring helpers
    // ------------------------------------------------------------------ //
    void clearLines();
    void updateDropSpeed();
    int  getDropSpeed() const;
    void checkAndSaveHighScore();

    // ------------------------------------------------------------------ //
    //  Input helper
    // ------------------------------------------------------------------ //
    void handlePlayingInput();
};
