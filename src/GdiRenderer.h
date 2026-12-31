#pragma once
#include "IRenderer.h"
#include "GameBoard.h"
#include "Tetromino.h"
#include "ScoreSystem.h"
#include <windows.h>
#include <string>
#include <array>

// ---------------------------------------------------------------------------
// GdiRenderer
//
// IRenderer implementation using a Win32 window and GDI for drawing.
// Opens a dedicated window (separate from the console) and renders the game
// as colored rectangular tiles — one tile per board cell, one color per
// tetromino type.
//
// Window message processing runs on the same thread as the game loop via
// PeekMessage so it never blocks.  The window is destroyed when this object
// is destroyed.
// ---------------------------------------------------------------------------
class GdiRenderer : public IRenderer {
public:
    GdiRenderer();
    ~GdiRenderer() override;

    // IRenderer
    void renderBoard(const GameBoard& board)                    override;
    void renderTetromino(const Tetromino& tetromino)            override;
    void renderScore(const ScoreSystem& score)                  override;
    void renderNextPiece(TetrominoType type)                    override;
    void renderPauseOverlay()                                   override;
    void renderGameOverOverlay(int finalScore, int highScore)   override;
    void renderMenu()                                           override;
    void clear()                                               override;
    void present()                                             override;
    void setHighScore(int highScore)                           override;

private:
    // ------------------------------------------------------------------ //
    //  Window / GDI handles
    // ------------------------------------------------------------------ //
    HWND      hwnd          = nullptr;
    HDC       hdcMem        = nullptr;   // off-screen back-buffer DC
    HBITMAP   hbmMem        = nullptr;   // back-buffer bitmap
    HBITMAP   hbmOld        = nullptr;
    HFONT     hFontLarge    = nullptr;
    HFONT     hFontSmall    = nullptr;
    int       clientW       = 0;
    int       clientH       = 0;

    // ------------------------------------------------------------------ //
    //  Layout constants  (pixels)
    // ------------------------------------------------------------------ //
    static constexpr int TILE        = 28;   // cell size in pixels
    static constexpr int BORDER      = 2;    // tile border thickness
    static constexpr int BOARD_OX    = 20;   // board left offset from window
    static constexpr int BOARD_OY    = 50;   // board top  offset from window
    static constexpr int PANEL_OX    = BOARD_OX + Constants::BOARD_WIDTH * TILE + 20;
    static constexpr int PANEL_W     = 160;
    static constexpr int PREVIEW_SZ  = 24;   // preview tile size

    // ------------------------------------------------------------------ //
    //  Cached game state (set by render* calls, flushed in present())
    // ------------------------------------------------------------------ //
    const GameBoard*  cachedBoard   = nullptr;
    const Tetromino*  cachedPiece   = nullptr;
    int               cachedScore   = 0;
    int               cachedLevel   = 1;
    int               cachedLines   = 0;
    TetrominoType     cachedNext    = TetrominoType::I;
    int               cachedHighScore = 0;

    // Overlay flags — set by renderPauseOverlay / renderGameOverOverlay,
    // cleared by clear().
    bool overlayPause    = false;
    bool overlayGameOver = false;
    int  overlayScore    = 0;
    int  overlayHigh     = 0;

    // Menu flag
    bool showMenu = true;

    // ------------------------------------------------------------------ //
    //  Private helpers
    // ------------------------------------------------------------------ //
    bool createWindow();
    void createBackBuffer();
    void destroyBackBuffer();
    void processMessages();

    // Drawing primitives (all draw to hdcMem)
    void drawTile(int col, int row, COLORREF fill, COLORREF border);
    void drawPreviewTile(int px, int py, COLORREF fill);
    void drawText(int x, int y, const std::string& text, HFONT font, COLORREF color,
                  UINT align = TA_LEFT);
    void fillRect(int x, int y, int w, int h, COLORREF color);
    void drawRect(int x, int y, int w, int h, COLORREF color, int thickness = 1);

    // Frame composition
    void paintFrame();
    void paintBoard();
    void paintHud();
    void paintNextPiece();
    void paintPauseOverlay();
    void paintGameOverOverlay();
    void paintMenuScreen();

    // Color table
    static COLORREF tileColor(TetrominoType type);
    static COLORREF tileBorder(TetrominoType type);

    // Window procedure (static; dispatches to instance via GWLP_USERDATA)
    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

    // Window class name
    static constexpr const wchar_t* WNDCLASS_NAME = L"BlixGdiRenderer";
};
