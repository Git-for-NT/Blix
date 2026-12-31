#pragma once
#ifndef NOMINMAX
#define NOMINMAX   // prevent windows.h from defining min/max macros
#endif
#include "IRenderer.h"
#include "GameSnapshot.h"
#include <windows.h>
#include <string>
#include <array>

// ---------------------------------------------------------------------------
// GdiRenderer
//
// IRenderer implementation using a Win32 window and GDI double-buffering.
//
// All pixel layout is derived from a single `tileSize` parameter passed to
// the constructor — change that one value to resize the entire game window.
// The default tile size of 36 px gives a comfortable 620 x 800 px window.
//
// The renderer is completely decoupled from game logic: it only reads a
// GameSnapshot value and decides how to paint it.
// ---------------------------------------------------------------------------
class GdiRenderer : public IRenderer {
public:
    // tileSize: pixel size of one board cell.
    //   36 → ~620×800 px window  (default, comfortably larger than before)
    //   28 → ~500×650 px window  (previous size)
    //   48 → ~810×1050 px window (large monitor)
    explicit GdiRenderer(int tileSize = 36);
    ~GdiRenderer() override;

    // IRenderer
    void render (const GameSnapshot& snapshot) override;
    void present()                             override;

private:
    // ------------------------------------------------------------------ //
    //  Layout  — every pixel dimension derives from tileSize
    // ------------------------------------------------------------------ //
    struct Layout {
        int tile;       // board cell size in pixels
        int border;     // bevel border thickness per tile
        int boardOX;    // board left margin
        int boardOY;    // board top margin
        int panelOX;    // right-panel left edge
        int panelW;     // right-panel width
        int previewSz;  // next-piece preview tile size
        int clientW;    // total window client width
        int clientH;    // total window client height
        // Font sizes (derived)
        int fontLarge;
        int fontSmall;
    };
    static Layout makeLayout(int tileSize);
    Layout layout;

    // ------------------------------------------------------------------ //
    //  Window / GDI handles
    // ------------------------------------------------------------------ //
    HWND    hwnd    = nullptr;
    HDC     hdcMem  = nullptr;
    HBITMAP hbmMem  = nullptr;
    HBITMAP hbmOld  = nullptr;
    HFONT   hFontLarge = nullptr;
    HFONT   hFontSmall = nullptr;

    // ------------------------------------------------------------------ //
    //  Last-screen tracking (to detect transitions for one-shot redraws)
    // ------------------------------------------------------------------ //
    RenderScreen lastScreen = RenderScreen::Menu;

    // ------------------------------------------------------------------ //
    //  Private helpers
    // ------------------------------------------------------------------ //
    bool createWindow();
    void createBackBuffer();
    void destroyBackBuffer();
    void recreateFonts();
    void processMessages();

    // Frame painters — each reads only the snapshot
    void paintMenu    (const GameSnapshot& s);
    void paintPlaying (const GameSnapshot& s);
    void paintPaused  (const GameSnapshot& s);
    void paintGameOver(const GameSnapshot& s);

    // Shared sub-painters
    void paintBoard   (const GameSnapshot& s);
    void paintHud     (const GameSnapshot& s);
    void paintNextPiece(const GameSnapshot& s);

    // Overlay painters (drawn on top of the board)
    void paintPauseOverlay   ();
    void paintGameOverOverlay(const GameSnapshot& s);

    // Drawing primitives (all target hdcMem)
    void drawTile   (int col, int row, COLORREF fill, COLORREF bevel);
    void fillRect   (int x, int y, int w, int h, COLORREF color);
    void drawRect   (int x, int y, int w, int h, COLORREF color, int thick = 1);
    void drawText   (int x, int y, const std::string& text,
                     HFONT font, COLORREF color, UINT align = TA_LEFT);

    // Color table
    static COLORREF tileColor (TetrominoType t);
    static COLORREF tileBorder(TetrominoType t);

    // Preview shape helper
    static std::array<Position, 4> previewShape(TetrominoType t);

    // Window procedure
    static LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
    static constexpr const wchar_t* WNDCLASS_NAME = L"BlixGdiRenderer";
};
