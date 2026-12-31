#include "ConsoleRenderer.h"
#include "Constants.h"
#include <iostream>
#include <string>

// ---------------------------------------------------------------------------
// Construction / Destruction
// ---------------------------------------------------------------------------

ConsoleRenderer::ConsoleRenderer() {
    SetConsoleOutputCP(CP_UTF8);
    hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    if (GetConsoleScreenBufferInfo(hConsole, &csbi))
        defaultAttrib = csbi.wAttributes;
}

ConsoleRenderer::~ConsoleRenderer() {
    if (hConsole != INVALID_HANDLE_VALUE)
        SetConsoleTextAttribute(hConsole, defaultAttrib);
}

// ---------------------------------------------------------------------------
// IRenderer — present  (console output is immediate; nothing to flush)
// ---------------------------------------------------------------------------

void ConsoleRenderer::present() { /* intentionally empty */ }

// ---------------------------------------------------------------------------
// IRenderer — render
//
// Routes to the right per-screen helper.  Clears the screen on transitions
// between fundamentally different layouts (menu ↔ board screens).
// ---------------------------------------------------------------------------

void ConsoleRenderer::render(const GameSnapshot& snap) {
    // Detect layout-breaking transitions and clear the screen
    bool wasBoard  = (lastScreen == RenderScreen::Playing  ||
                      lastScreen == RenderScreen::Paused   ||
                      lastScreen == RenderScreen::GameOver);
    bool isBoard   = (snap.screen == RenderScreen::Playing  ||
                      snap.screen == RenderScreen::Paused   ||
                      snap.screen == RenderScreen::GameOver);
    bool transition = firstFrame
                   || (snap.screen == RenderScreen::Menu && lastScreen != RenderScreen::Menu)
                   || (isBoard && !wasBoard);
    if (transition) clearScreen();

    switch (snap.screen) {
        case RenderScreen::Menu:     renderMenu    (snap); break;
        case RenderScreen::Playing:  renderPlaying (snap); break;
        case RenderScreen::Paused:   renderPaused  (snap); break;
        case RenderScreen::GameOver: renderGameOver(snap); break;
    }

    lastScreen = snap.screen;
    firstFrame = false;
}

// ---------------------------------------------------------------------------
// Menu screen
// ---------------------------------------------------------------------------

void ConsoleRenderer::renderMenu(const GameSnapshot& s) {
    // Only redraw on first entry — the menu is static
    if (lastScreen == RenderScreen::Menu && !firstFrame) return;

    setCursorPosition(0, 0);
    // Unicode double-line box  (UTF-8 sequences)
    std::cout << "\n\n";
    std::cout << "  \xe2\x95\x94\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x97\n";
    std::cout << "  \xe2\x95\x91      B L I X          \xe2\x95\x91\n";
    std::cout << "  \xe2\x95\x91   (Tetris Clone)      \xe2\x95\x91\n";
    std::cout << "  \xe2\x95\x91                       \xe2\x95\x91\n";

    char hsLine[48];
    snprintf(hsLine, sizeof(hsLine), "  \xe2\x95\x91  Best: %-14d\xe2\x95\x91", s.highScore);
    std::cout << hsLine << "\n";

    std::cout << "  \xe2\x95\x91                       \xe2\x95\x91\n";
    std::cout << "  \xe2\x95\x91  Enter / Space: Play  \xe2\x95\x91\n";
    std::cout << "  \xe2\x95\x91  Escape:        Quit  \xe2\x95\x91\n";
    std::cout << "  \xe2\x95\x9a\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x9d\n";
}

// ---------------------------------------------------------------------------
// Playing screen (board + active piece + HUD, redrawn every frame)
// ---------------------------------------------------------------------------

void ConsoleRenderer::renderPlaying(const GameSnapshot& s) {
    renderBoard(s);
}

// ---------------------------------------------------------------------------
// Paused — board stays visible, overlay printed below board
// ---------------------------------------------------------------------------

void ConsoleRenderer::renderPaused(const GameSnapshot& s) {
    renderBoard(s);

    // Overlay drawn at mid-board using cursor positioning
    // Board inner width = BOARD_WIDTH*2 chars = 20.  Box = 15 chars wide.
    // Padding = (20-15)/2 = 2 → start at console col 3 (1 border + 2 padding)
    const int col = 3;
    const int row = 9;   // mid-board row

    setCursorPosition(col, row);
    std::cout << "\xe2\x94\x8c\xe2\x94\x80\xe2\x94\x80\xe2\x94\x80\xe2\x94\x80\xe2\x94\x80\xe2\x94\x80\xe2\x94\x80\xe2\x94\x80\xe2\x94\x80\xe2\x94\x80\xe2\x94\x80\xe2\x94\x80\xe2\x94\x80\xe2\x94\x90";
    setCursorPosition(col, row + 1);
    std::cout << "\xe2\x94\x82  ** PAUSED **  \xe2\x94\x82";
    setCursorPosition(col, row + 2);
    std::cout << "\xe2\x94\x94\xe2\x94\x80\xe2\x94\x80\xe2\x94\x80\xe2\x94\x80\xe2\x94\x80\xe2\x94\x80\xe2\x94\x80\xe2\x94\x80\xe2\x94\x80\xe2\x94\x80\xe2\x94\x80\xe2\x94\x80\xe2\x94\x80\xe2\x94\x98";
}

// ---------------------------------------------------------------------------
// Game over — board stays visible, overlay printed below board
// ---------------------------------------------------------------------------

void ConsoleRenderer::renderGameOver(const GameSnapshot& s) {
    // Only redraw on first entry
    if (lastScreen == RenderScreen::GameOver && !firstFrame) return;

    renderBoard(s);

    const int col = 0;
    const int row = 22;  // just below board bottom border

    setCursorPosition(col, row);
    std::cout << "  \xe2\x95\x94\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x97";
    setCursorPosition(col, row + 1);
    std::cout << "  \xe2\x95\x91    ** GAME  OVER **   \xe2\x95\x91";
    setCursorPosition(col, row + 2);
    std::cout << "  \xe2\x95\x91                     \xe2\x95\x91";

    setCursorPosition(col, row + 3);
    char scoreLine[40];
    snprintf(scoreLine, sizeof(scoreLine),
             "  \xe2\x95\x91   Score: %-10d  \xe2\x95\x91", s.score);
    std::cout << scoreLine;

    setCursorPosition(col, row + 4);
    char hsLine[40];
    bool newRecord = (s.score > 0 && s.score >= s.highScore);
    if (newRecord)
        snprintf(hsLine, sizeof(hsLine), "  \xe2\x95\x91   Best:  %-10d* \xe2\x95\x91", s.highScore);
    else
        snprintf(hsLine, sizeof(hsLine), "  \xe2\x95\x91   Best:  %-10d  \xe2\x95\x91", s.highScore);
    std::cout << hsLine;

    setCursorPosition(col, row + 5);
    std::cout << "  \xe2\x95\x91                     \xe2\x95\x91";
    setCursorPosition(col, row + 6);
    std::cout << "  \xe2\x95\x91  Enter/Space: Menu  \xe2\x95\x91";
    setCursorPosition(col, row + 7);
    std::cout << "  \xe2\x95\x91  Escape:      Quit  \xe2\x95\x91";
    setCursorPosition(col, row + 8);
    std::cout << "  \xe2\x95\x9a\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x90\xe2\x95\x9d";
}

// ---------------------------------------------------------------------------
// Board renderer — single pass draws board + piece + side HUD
// Repositions cursor to (0,0) each frame; no cls needed.
// ---------------------------------------------------------------------------

void ConsoleRenderer::renderBoard(const GameSnapshot& s) {
    setCursorPosition(0, 0);

    // Build lookup tables for active piece and ghost piece positions
    bool pieceAt[Constants::BOARD_HEIGHT][Constants::BOARD_WIDTH] = {};
    bool ghostAt[Constants::BOARD_HEIGHT][Constants::BOARD_WIDTH] = {};

    if (s.activePiece.has_value()) {
        for (const auto& blk : s.activePiece->blocks) {
            if (blk.y >= 0 && blk.y < Constants::BOARD_HEIGHT &&
                blk.x >= 0 && blk.x < Constants::BOARD_WIDTH)
                pieceAt[blk.y][blk.x] = true;
        }
    }
    if (s.ghostPiece.has_value()) {
        for (const auto& blk : s.ghostPiece->blocks) {
            if (blk.y >= 0 && blk.y < Constants::BOARD_HEIGHT &&
                blk.x >= 0 && blk.x < Constants::BOARD_WIDTH)
                ghostAt[blk.y][blk.x] = true;
        }
    }

    // Top border
    // ╔══════════════════════╗  TETRIS
    std::cout << "\xe2\x95\x94";
    for (int i = 0; i < Constants::BOARD_WIDTH * 2; ++i) std::cout << "\xe2\x95\x90";
    std::cout << "\xe2\x95\x97  BLIX\n";

    for (int row = 0; row < Constants::BOARD_HEIGHT; ++row) {
        std::cout << "\xe2\x95\x91";   // left border ║

        for (int col = 0; col < Constants::BOARD_WIDTH; ++col) {
            if (pieceAt[row][col]) {
                // Active piece — solid letter
                char c = charForType(s.activePiece->type);
                std::cout << c << ' ';
            } else if (s.board[row][col].has_value()) {
                // Fixed cell
                char c = charForType(*s.board[row][col]);
                std::cout << c << ' ';
            } else if (ghostAt[row][col]) {
                // Ghost piece — middle dot to distinguish from empty space
                std::cout << "\xc2\xb7 ";  // UTF-8 middle dot (U+00B7)
            } else {
                std::cout << "  ";
            }
        }

        std::cout << "\xe2\x95\x91";   // right border ║

        // ── Side panel ──────────────────────────────────────────── //
        switch (row) {
            case 1:  printf("  Score:"); break;
            case 2:  printf("  %-10d", s.score); break;
            case 4:  printf("  Level:"); break;
            case 5:  printf("  %-10d", s.level); break;
            case 7:  printf("  Lines:"); break;
            case 8:  printf("  %-10d", s.linesCleared); break;
            case 10: printf("  Next:"); break;
            case 11: case 12: case 13: case 14: {
                // 4-row preview grid
                int previewRow = row - 11;
                auto shape = previewShape(s.nextPiece);
                std::cout << "  ";
                for (int px = 0; px < 4; ++px) {
                    bool filled = false;
                    for (const auto& blk : shape)
                        if (blk.x == px && blk.y == previewRow) { filled = true; break; }
                    if (filled)
                        std::cout << charForType(s.nextPiece) << ' ';
                    else
                        std::cout << "  ";
                }
                break;
            }
            default: break;
        }

        std::cout << '\n';
    }

    // Bottom border
    std::cout << "\xe2\x95\x9a";
    for (int i = 0; i < Constants::BOARD_WIDTH * 2; ++i) std::cout << "\xe2\x95\x90";
    std::cout << "\xe2\x95\x9d\n";
    std::cout << "\nControls: "
                 "\xe2\x86\x90\xe2\x86\x92\xe2\x86\x93 move  "
                 "\xe2\x86\x91 rotate  "
                 "Space drop  "
                 "Esc pause  \n";
}

// ---------------------------------------------------------------------------
// Console helpers
// ---------------------------------------------------------------------------

void ConsoleRenderer::clearScreen() {
    system("cls");
}

void ConsoleRenderer::setCursorPosition(int x, int y) {
    COORD coord{ static_cast<SHORT>(x), static_cast<SHORT>(y) };
    SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), coord);
}

// ---------------------------------------------------------------------------
// Character / shape helpers
// ---------------------------------------------------------------------------

char ConsoleRenderer::charForType(TetrominoType t) {
    switch (t) {
        case TetrominoType::I: return 'I';
        case TetrominoType::O: return 'O';
        case TetrominoType::T: return 'T';
        case TetrominoType::S: return 'S';
        case TetrominoType::Z: return 'Z';
        case TetrominoType::J: return 'J';
        case TetrominoType::L: return 'L';
        default:               return '?';
    }
}

std::array<Position, 4> ConsoleRenderer::previewShape(TetrominoType t) {
    switch (t) {
        case TetrominoType::I: return {Position{0,1},{1,1},{2,1},{3,1}};
        case TetrominoType::O: return {Position{1,1},{2,1},{1,2},{2,2}};
        case TetrominoType::T: return {Position{1,0},{0,1},{1,1},{2,1}};
        case TetrominoType::S: return {Position{1,0},{2,0},{0,1},{1,1}};
        case TetrominoType::Z: return {Position{0,0},{1,0},{1,1},{2,1}};
        case TetrominoType::J: return {Position{0,0},{0,1},{1,1},{2,1}};
        case TetrominoType::L: return {Position{2,0},{0,1},{1,1},{2,1}};
        default:               return {Position{0,0},{1,0},{2,0},{3,0}};
    }
}
