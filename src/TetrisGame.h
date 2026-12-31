#pragma once
#include "GameBoard.h"
#include "TetrominoManager.h"
#include "IRenderer.h"
#include "ScoreSystem.h"
#include "IInputHandler.h"
#include "IConfigManager.h"
#include <chrono>

enum class GameState {
    Menu,
    Playing,
    Paused,
    GameOver
};

class TetrisGame {
public:
    // All three dependencies must outlive TetrisGame (owned by TetrisApplication).
    explicit TetrisGame(IInputHandler& inputHandler,
                        IConfigManager& configManager,
                        IRenderer& renderer);

    void run();

    // Accessors for testing / external inspection
    GameState getState()        const { return state; }
    int getScore()              const { return scoreSystem.getScore(); }
    int getLevel()              const { return scoreSystem.getLevel(); }
    int getLinesCleared()       const { return scoreSystem.getLinesCleared(); }
    int getHighScore()          const { return highScore; }

private:
    // ------------------------------------------------------------------ //
    //  Components
    // ------------------------------------------------------------------ //
    GameBoard        board;
    TetrominoManager pieceManager;
    IRenderer&       renderer;    // injected; owned by TetrisApplication
    ScoreSystem      scoreSystem;

    // ------------------------------------------------------------------ //
    //  State machine
    // ------------------------------------------------------------------ //
    GameState state;

    void transitionTo(GameState newState);

    // ------------------------------------------------------------------ //
    //  Drop timing
    // ------------------------------------------------------------------ //
    std::chrono::milliseconds              dropInterval;
    std::chrono::steady_clock::time_point  lastDropTime;

    // ------------------------------------------------------------------ //
    //  Game-loop phases
    // ------------------------------------------------------------------ //
    void update();
    void render();

    void updateMenu();
    void updatePlaying();
    void updatePaused();
    void updateGameOver();

    void renderMenu();
    void renderPlaying();
    void renderPaused();
    void renderGameOver();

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

    // ------------------------------------------------------------------ //
    //  Input
    // ------------------------------------------------------------------ //
    IInputHandler&  input;
    IConfigManager& config;

    void handlePlayingInput();

    // ------------------------------------------------------------------ //
    //  High score
    // ------------------------------------------------------------------ //
    int  highScore;
    void checkAndSaveHighScore();

    // Avoid redundant static-screen redraws
    GameState lastRenderedState;
    bool      needsStaticRedraw;
};
