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
{
}

// ---------------------------------------------------------------------------
// Main game loop
// ---------------------------------------------------------------------------

void TetrisGame::run() {
    while (true) {
        update();

        // Build a pure-data snapshot and hand it to the renderer.
        // The renderer owns all display decisions — game logic is done here.
        GameSnapshot snap = buildSnapshot();
        renderer.render(snap);
        renderer.present();

        std::this_thread::sleep_for(
            std::chrono::milliseconds(Constants::FRAME_TIME_MS));
    }
}

// ---------------------------------------------------------------------------
// Snapshot builder  — the single bridge between game logic and render layers
// ---------------------------------------------------------------------------

GameSnapshot TetrisGame::buildSnapshot() const {
    GameSnapshot snap;

    // Map GameState → RenderScreen
    switch (state) {
        case GameState::Menu:     snap.screen = RenderScreen::Menu;     break;
        case GameState::Playing:  snap.screen = RenderScreen::Playing;  break;
        case GameState::Paused:   snap.screen = RenderScreen::Paused;   break;
        case GameState::GameOver: snap.screen = RenderScreen::GameOver; break;
    }

    // Copy board cells
    for (int row = 0; row < Constants::BOARD_HEIGHT; ++row)
        for (int col = 0; col < Constants::BOARD_WIDTH; ++col)
            snap.board[row][col] = board.getCell(col, row);

    // Active piece + ghost piece (only during Playing / Paused)
    if (state == GameState::Playing || state == GameState::Paused) {
        if (pieceManager.hasCurrentPiece()) {
            const Tetromino& piece = pieceManager.getCurrentPiece();

            // Active piece
            GameSnapshot::ActivePiece ap;
            ap.type = piece.type;
            auto blks = piece.getBlockPositions();
            for (int i = 0; i < 4; ++i) ap.blocks[i] = blks[i];
            snap.activePiece = ap;

            // Ghost piece — simulate hard drop without moving the real piece
            Tetromino ghost = piece;
            while (true) {
                Tetromino dropped = ghost;
                dropped.position.y++;
                if (!board.isValidPosition(dropped)) break;
                ghost = dropped;
            }

            // Only add a ghost if it landed in a different row from the piece
            if (ghost.position.y != piece.position.y) {
                GameSnapshot::GhostPiece gp;
                gp.type = piece.type;
                auto gblks = ghost.getBlockPositions();
                for (int i = 0; i < 4; ++i) gp.blocks[i] = gblks[i];
                snap.ghostPiece = gp;
            }
        }
    }

    // HUD values
    snap.score        = scoreSystem.getScore();
    snap.level        = scoreSystem.getLevel();
    snap.linesCleared = scoreSystem.getLinesCleared();
    snap.highScore    = highScore;
    snap.nextPiece    = pieceManager.getNextPieceType();

    return snap;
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
                // Fresh start
                scoreSystem.reset();
                dropInterval = std::chrono::milliseconds(Constants::INITIAL_DROP_SPEED_MS);
                board.clear();
                spawnPiece();
            }
            // Resume from Paused: no reset
            lastDropTime = std::chrono::steady_clock::now();
            break;

        case GameState::Paused:
            break;

        case GameState::GameOver:
            checkAndSaveHighScore();
            break;
    }

    state = newState;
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
    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                       now - lastDropTime);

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
// High score
// ---------------------------------------------------------------------------

void TetrisGame::checkAndSaveHighScore() {
    const int current = scoreSystem.getScore();
    if (current > highScore) {
        highScore = current;
        config.saveHighScore(highScore);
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
