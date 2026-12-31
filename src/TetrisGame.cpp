#include "TetrisGame.h"
#include <windows.h>
#include <thread>
#include <algorithm>

// ---------------------------------------------------------------------------
// Construction
// ---------------------------------------------------------------------------

TetrisGame::TetrisGame(IInputHandler&  inputHandler,
                       IConfigManager& configManager,
                       IRenderer&      renderer)
    : input(inputHandler)
    , config(configManager)
    , renderer(renderer)
    , highScore(configManager.loadHighScore())
    , state(GameState::Menu)
    , dropInterval(std::chrono::milliseconds(Constants::INITIAL_DROP_SPEED_MS))
    , lastDropTime(std::chrono::steady_clock::now())
    , lastRenderedState(GameState::Menu)
    , needsStaticRedraw(true)
{
    renderer.setHighScore(highScore);
}

// ---------------------------------------------------------------------------
// Main game loop
// ---------------------------------------------------------------------------

void TetrisGame::run() {
    renderer.clear();

    while (true) {
        update();
        render();
        std::this_thread::sleep_for(
            std::chrono::milliseconds(Constants::FRAME_TIME_MS));
    }
}

// ---------------------------------------------------------------------------
// State machine
// ---------------------------------------------------------------------------

void TetrisGame::transitionTo(GameState newState) {
    if (state == newState) return;

    switch (newState) {
        case GameState::Menu:
            scoreSystem.reset();
            dropInterval = std::chrono::milliseconds(Constants::INITIAL_DROP_SPEED_MS);
            board.clear();
            break;

        case GameState::Playing:
            if (state == GameState::Menu) {
                scoreSystem.reset();
                dropInterval = std::chrono::milliseconds(Constants::INITIAL_DROP_SPEED_MS);
                board.clear();
                spawnPiece();
            }
            lastDropTime = std::chrono::steady_clock::now();
            break;

        case GameState::Paused:
            break;

        case GameState::GameOver:
            checkAndSaveHighScore();
            break;
    }

    state = newState;

    renderer.clear();
    lastRenderedState = newState;
    needsStaticRedraw = true;
}

// ---------------------------------------------------------------------------
// Update
// ---------------------------------------------------------------------------

void TetrisGame::update() {
    switch (state) {
        case GameState::Menu:     updateMenu();     break;
        case GameState::Playing:  updatePlaying();  break;
        case GameState::Paused:   updatePaused();   break;
        case GameState::GameOver: updateGameOver(); break;
    }
}

void TetrisGame::updateMenu() {
    input.update();

    if (input.wasJustConfirmPressed() || input.wasJustHardDropPressed()) {
        transitionTo(GameState::Playing);
    } else if (input.wasJustQuitPressed()) {
        ExitProcess(0);
    }
}

void TetrisGame::updatePlaying() {
    input.update();
    handlePlayingInput();

    if (state != GameState::Playing) return;

    auto now     = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - lastDropTime);

    if (elapsed >= dropInterval) {
        dropPiece();
        lastDropTime = now;
    }
}

void TetrisGame::updatePaused() {
    input.update();

    if (input.wasJustPausePressed() || input.wasJustQuitPressed()) {
        transitionTo(GameState::Playing);
    }
}

void TetrisGame::updateGameOver() {
    input.update();

    if (input.wasJustConfirmPressed() || input.wasJustHardDropPressed()) {
        transitionTo(GameState::Menu);
    } else if (input.wasJustQuitPressed()) {
        ExitProcess(0);
    }
}

// ---------------------------------------------------------------------------
// Render
// ---------------------------------------------------------------------------

void TetrisGame::render() {
    switch (state) {
        case GameState::Menu:     renderMenu();     break;
        case GameState::Playing:  renderPlaying();  break;
        case GameState::Paused:   renderPaused();   break;
        case GameState::GameOver: renderGameOver(); break;
    }
}

void TetrisGame::renderMenu() {
    if (!needsStaticRedraw) return;
    needsStaticRedraw = false;

    renderer.renderMenu();
    renderer.present();
}

void TetrisGame::renderPlaying() {
    const Tetromino* piece = pieceManager.hasCurrentPiece()
                           ? &pieceManager.getCurrentPiece()
                           : nullptr;

    renderer.renderBoard(board);
    if (piece) renderer.renderTetromino(*piece);
    renderer.renderScore(scoreSystem);
    renderer.renderNextPiece(pieceManager.getNextPieceType());
    renderer.present();
}

void TetrisGame::renderPaused() {
    renderer.renderPauseOverlay();
    renderer.present();
}

void TetrisGame::renderGameOver() {
    if (!needsStaticRedraw) return;
    needsStaticRedraw = false;

    renderer.renderGameOverOverlay(scoreSystem.getScore(), highScore);
    renderer.present();
}

// ---------------------------------------------------------------------------
// High score
// ---------------------------------------------------------------------------

void TetrisGame::checkAndSaveHighScore() {
    const int current = scoreSystem.getScore();
    if (current > highScore) {
        highScore = current;
        config.saveHighScore(highScore);
        renderer.setHighScore(highScore);
    }
}

// ---------------------------------------------------------------------------
// Piece lifecycle
// ---------------------------------------------------------------------------

void TetrisGame::spawnPiece() {
    pieceManager.spawnNewPiece();

    if (!board.isValidPosition(pieceManager.getCurrentPiece())) {
        transitionTo(GameState::GameOver);
    }
}

void TetrisGame::dropPiece() {
    if (!pieceManager.moveDown(board)) {
        lockPiece();
    }
}

void TetrisGame::lockPiece() {
    board.fixTetromino(pieceManager.getCurrentPiece());
    clearLines();
    spawnPiece();
}

// ---------------------------------------------------------------------------
// Scoring helpers
// ---------------------------------------------------------------------------

void TetrisGame::clearLines() {
    auto filledRows = board.getFilledRows();
    if (filledRows.empty()) return;

    int numLines = board.clearRows(filledRows);
    scoreSystem.addLines(numLines);
    updateDropSpeed();
}

void TetrisGame::updateDropSpeed() {
    dropInterval = std::chrono::milliseconds(scoreSystem.getDropSpeed());
}

int TetrisGame::getDropSpeed() const {
    return scoreSystem.getDropSpeed();
}

// ---------------------------------------------------------------------------
// Input helpers
// ---------------------------------------------------------------------------

void TetrisGame::handlePlayingInput() {
    if (input.wasJustPausePressed()) {
        transitionTo(GameState::Paused);
        return;
    }

    if (input.wasJustLeftPressed())   pieceManager.moveLeft(board);
    if (input.wasJustRightPressed())  pieceManager.moveRight(board);

    if (input.isDownPressed()) {
        if (pieceManager.moveDown(board))
            scoreSystem.addBonus(1);
    }

    if (input.wasJustRotatePressed())  pieceManager.rotate(board);

    if (input.wasJustHardDropPressed()) {
        int rows = pieceManager.hardDrop(board);
        scoreSystem.addBonus(rows * 2);
        lockPiece();
        lastDropTime = std::chrono::steady_clock::now();
    }
}
