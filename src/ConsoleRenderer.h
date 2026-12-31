#pragma once
#include "IRenderer.h"
#include "GameSnapshot.h"
#include <windows.h>
#include <array>
#include <string>

// ---------------------------------------------------------------------------
// ConsoleRenderer
//
// IRenderer implementation using the Windows Console API.
// Reads a GameSnapshot and draws to the console each frame.
//
// Flicker-free technique: cursor is repositioned to (0,0) rather than
// clearing the screen on every frame.  system("cls") is only called on
// screen transitions (menu ↔ playing ↔ game over).
// ---------------------------------------------------------------------------
class ConsoleRenderer : public IRenderer {
public:
    ConsoleRenderer();
    ~ConsoleRenderer() override;

    // IRenderer
    void render (const GameSnapshot& snapshot) override;
    void present()                             override;  // no-op for console

private:
    HANDLE  hConsole      = INVALID_HANDLE_VALUE;
    WORD    defaultAttrib = 7;

    // Track last screen so we know when to do a full cls
    RenderScreen lastScreen = RenderScreen::Menu;
    bool         firstFrame = true;

    // Per-screen render helpers
    void renderMenu    (const GameSnapshot& s);
    void renderPlaying (const GameSnapshot& s);
    void renderPaused  (const GameSnapshot& s);
    void renderGameOver(const GameSnapshot& s);

    // Shared sub-renderers
    void renderBoard   (const GameSnapshot& s);  // board + active piece + HUD in one pass

    // Console helpers
    void setCursorPosition(int x, int y);
    void clearScreen();

    // Character / shape helpers
    static char                     charForType(TetrominoType t);
    static std::array<Position, 4>  previewShape(TetrominoType t);
};
