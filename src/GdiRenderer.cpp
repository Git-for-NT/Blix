#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "GdiRenderer.h"
#include "Constants.h"
#include <string>
#include <algorithm>

// ---------------------------------------------------------------------------
// UI colour palette
// ---------------------------------------------------------------------------
static constexpr COLORREF COL_BG       = RGB( 18,  18,  24);
static constexpr COLORREF COL_BOARD_BG = RGB( 28,  28,  36);
static constexpr COLORREF COL_GRID     = RGB( 45,  45,  58);
static constexpr COLORREF COL_BORDER   = RGB( 90,  90, 120);
static constexpr COLORREF COL_TEXT     = RGB(220, 220, 230);
static constexpr COLORREF COL_TEXT_DIM = RGB(130, 130, 150);
static constexpr COLORREF COL_OVERLAY  = RGB( 10,  10,  18);
static constexpr COLORREF COL_GOLD     = RGB(255, 210,  40);

// ---------------------------------------------------------------------------
// Tile colour table
// ---------------------------------------------------------------------------
COLORREF GdiRenderer::tileColor(TetrominoType t) {
    switch (t) {
        case TetrominoType::I: return RGB(  0, 220, 220);
        case TetrominoType::O: return RGB(240, 220,   0);
        case TetrominoType::T: return RGB(180,   0, 220);
        case TetrominoType::S: return RGB(  0, 200,  60);
        case TetrominoType::Z: return RGB(220,  30,  30);
        case TetrominoType::J: return RGB( 30,  80, 220);
        case TetrominoType::L: return RGB(240, 130,   0);
        default:               return RGB(160, 160, 160);
    }
}
COLORREF GdiRenderer::tileBorder(TetrominoType t) {
    switch (t) {
        case TetrominoType::I: return RGB(  0, 140, 140);
        case TetrominoType::O: return RGB(180, 160,   0);
        case TetrominoType::T: return RGB(110,   0, 150);
        case TetrominoType::S: return RGB(  0, 130,  40);
        case TetrominoType::Z: return RGB(150,  10,  10);
        case TetrominoType::J: return RGB( 20,  50, 160);
        case TetrominoType::L: return RGB(180,  90,   0);
        default:               return RGB( 80,  80,  80);
    }
}

// ---------------------------------------------------------------------------
// Layout factory  — every pixel dimension derives from tileSize
// ---------------------------------------------------------------------------
GdiRenderer::Layout GdiRenderer::makeLayout(int tile) {
    Layout L;
    L.tile      = tile;
    L.border    = std::max(1, tile / 14);        // ~2px at tile=28, ~3px at tile=36
    L.boardOX   = tile;                          // left margin = 1 tile
    L.boardOY   = tile * 2;                      // top margin  = 2 tiles
    L.panelW    = tile * 6;                      // panel width = 6 tiles (~168-216px)
    L.previewSz = tile - 4;                      // slightly smaller than a tile
    L.panelOX   = L.boardOX
                  + Constants::BOARD_WIDTH * tile
                  + tile;                        // 1-tile gap between board and panel
    L.clientW   = L.panelOX + L.panelW + tile;  // right margin = 1 tile
    L.clientH   = L.boardOY
                  + Constants::BOARD_HEIGHT * tile
                  + tile * 2;                   // bottom margin = 2 tiles
    L.fontLarge = std::max(14, tile * 22 / 28); // scale fonts proportionally
    L.fontSmall = std::max(11, tile * 16 / 28);
    return L;
}

// ---------------------------------------------------------------------------
// Construction / Destruction
// ---------------------------------------------------------------------------
GdiRenderer::GdiRenderer(int tileSize)
    : layout(makeLayout(tileSize))
{
    if (!createWindow()) {
        MessageBoxW(nullptr, L"Failed to create GDI window.", L"Blix", MB_ICONERROR);
    }
}

GdiRenderer::~GdiRenderer() {
    if (hFontLarge) { DeleteObject(hFontLarge); hFontLarge = nullptr; }
    if (hFontSmall) { DeleteObject(hFontSmall); hFontSmall = nullptr; }
    destroyBackBuffer();
    if (hwnd) { DestroyWindow(hwnd); hwnd = nullptr; }
    UnregisterClassW(WNDCLASS_NAME, GetModuleHandleW(nullptr));
}

// ---------------------------------------------------------------------------
// Window creation
// ---------------------------------------------------------------------------
bool GdiRenderer::createWindow() {
    HINSTANCE hInst = GetModuleHandleW(nullptr);

    WNDCLASSEXW wc   = {};
    wc.cbSize        = sizeof(wc);
    wc.style         = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = hInst;
    wc.hCursor       = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
    wc.lpszClassName = WNDCLASS_NAME;
    RegisterClassExW(&wc);

    RECT r = { 0, 0, layout.clientW, layout.clientH };
    AdjustWindowRect(&r, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, FALSE);
    int winW = r.right  - r.left;
    int winH = r.bottom - r.top;

    int screenW = GetSystemMetrics(SM_CXSCREEN);
    int screenH = GetSystemMetrics(SM_CYSCREEN);
    int posX    = (screenW - winW) / 2;
    int posY    = (screenH - winH) / 2;

    hwnd = CreateWindowExW(0, WNDCLASS_NAME, L"Blix",
                           WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
                           posX, posY, winW, winH,
                           nullptr, nullptr, hInst, this);
    if (!hwnd) return false;

    recreateFonts();
    createBackBuffer();
    ShowWindow(hwnd, SW_SHOWNORMAL);
    UpdateWindow(hwnd);
    return true;
}

void GdiRenderer::recreateFonts() {
    if (hFontLarge) { DeleteObject(hFontLarge); hFontLarge = nullptr; }
    if (hFontSmall) { DeleteObject(hFontSmall); hFontSmall = nullptr; }

    hFontLarge = CreateFontW(layout.fontLarge, 0, 0, 0, FW_BOLD,   FALSE, FALSE, FALSE,
                             DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    hFontSmall = CreateFontW(layout.fontSmall, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                             DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
}

void GdiRenderer::createBackBuffer() {
    if (!hwnd) return;
    HDC hdc = GetDC(hwnd);
    hdcMem  = CreateCompatibleDC(hdc);
    hbmMem  = CreateCompatibleBitmap(hdc, layout.clientW, layout.clientH);
    hbmOld  = static_cast<HBITMAP>(SelectObject(hdcMem, hbmMem));
    ReleaseDC(hwnd, hdc);
}

void GdiRenderer::destroyBackBuffer() {
    if (hdcMem) {
        SelectObject(hdcMem, hbmOld);
        DeleteObject(hbmMem);
        DeleteDC(hdcMem);
        hdcMem = nullptr; hbmMem = nullptr; hbmOld = nullptr;
    }
}

// ---------------------------------------------------------------------------
// Window procedure
// ---------------------------------------------------------------------------
LRESULT CALLBACK GdiRenderer::WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_CREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA,
                          reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
        return 0;
    }
    auto* self = reinterpret_cast<GdiRenderer*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    switch (msg) {
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            if (self && self->hdcMem)
                BitBlt(hdc, 0, 0, self->layout.clientW, self->layout.clientH,
                       self->hdcMem, 0, 0, SRCCOPY);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_ERASEBKGND: return 1;
        case WM_CLOSE:   ExitProcess(0); return 0;
        case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

// ---------------------------------------------------------------------------
// IRenderer — render + present
// ---------------------------------------------------------------------------
void GdiRenderer::render(const GameSnapshot& snap) {
    if (!hdcMem) return;

    // Background
    fillRect(0, 0, layout.clientW, layout.clientH, COL_BG);

    switch (snap.screen) {
        case RenderScreen::Menu:     paintMenu    (snap); break;
        case RenderScreen::Playing:  paintPlaying (snap); break;
        case RenderScreen::Paused:   paintPaused  (snap); break;
        case RenderScreen::GameOver: paintGameOver(snap); break;
    }

    lastScreen = snap.screen;
}

void GdiRenderer::present() {
    if (!hwnd || !hdcMem) return;
    processMessages();
    HDC hdc = GetDC(hwnd);
    BitBlt(hdc, 0, 0, layout.clientW, layout.clientH, hdcMem, 0, 0, SRCCOPY);
    ReleaseDC(hwnd, hdc);
}

// ---------------------------------------------------------------------------
// Message pump
// ---------------------------------------------------------------------------
void GdiRenderer::processMessages() {
    MSG msg;
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT) ExitProcess(0);
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
}

// ---------------------------------------------------------------------------
// Screen painters
// ---------------------------------------------------------------------------
void GdiRenderer::paintMenu(const GameSnapshot& s) {
    int cx = layout.clientW / 2;
    int cy = layout.clientH / 2;
    int bw = layout.tile * 11;
    int bh = layout.tile * 9;
    int bx = cx - bw / 2;
    int by = cy - bh / 2;

    fillRect(bx, by, bw, bh, COL_OVERLAY);
    drawRect(bx, by, bw, bh, COL_BORDER, 2);

    int ty = by + layout.tile;
    drawText(cx, ty, "B L I X",       hFontLarge, COL_TEXT,     TA_CENTER); ty += layout.tile + 4;
    drawText(cx, ty, "Tetris Clone",  hFontSmall, COL_TEXT_DIM, TA_CENTER); ty += layout.tile + 8;

    std::string hs = "Best: " + std::to_string(s.highScore);
    drawText(cx, ty, hs,              hFontSmall, COL_GOLD,     TA_CENTER); ty += layout.tile + 8;

    drawText(cx, ty, "Enter / Space", hFontSmall, COL_TEXT,     TA_CENTER); ty += layout.fontSmall + 4;
    drawText(cx, ty, "to play",       hFontSmall, COL_TEXT_DIM, TA_CENTER); ty += layout.tile + 4;
    drawText(cx, ty, "Escape to quit",hFontSmall, COL_TEXT_DIM, TA_CENTER);
}

void GdiRenderer::paintPlaying(const GameSnapshot& s) {
    paintBoard   (s);
    paintHud     (s);
    paintNextPiece(s);
}

void GdiRenderer::paintPaused(const GameSnapshot& s) {
    paintBoard   (s);
    paintHud     (s);
    paintNextPiece(s);
    paintPauseOverlay();
}

void GdiRenderer::paintGameOver(const GameSnapshot& s) {
    paintBoard   (s);
    paintHud     (s);
    paintNextPiece(s);
    paintGameOverOverlay(s);
}

// ---------------------------------------------------------------------------
// Board
// ---------------------------------------------------------------------------
void GdiRenderer::paintBoard(const GameSnapshot& s) {
    const int t  = layout.tile;
    const int bx = layout.boardOX;
    const int by = layout.boardOY;
    const int bw = Constants::BOARD_WIDTH  * t;
    const int bh = Constants::BOARD_HEIGHT * t;

    fillRect(bx, by, bw, bh, COL_BOARD_BG);
    drawRect(bx - 2, by - 2, bw + 4, bh + 4, COL_BORDER, 2);

    // Grid lines
    HPEN hPenGrid = CreatePen(PS_SOLID, 1, COL_GRID);
    HPEN hPenOld  = static_cast<HPEN>(SelectObject(hdcMem, hPenGrid));
    for (int col = 1; col < Constants::BOARD_WIDTH; ++col) {
        int x = bx + col * t;
        MoveToEx(hdcMem, x, by,      nullptr);
        LineTo  (hdcMem, x, by + bh);
    }
    for (int row = 1; row < Constants::BOARD_HEIGHT; ++row) {
        int y = by + row * t;
        MoveToEx(hdcMem, bx,      y, nullptr);
        LineTo  (hdcMem, bx + bw, y);
    }
    SelectObject(hdcMem, hPenOld);
    DeleteObject(hPenGrid);

    // Fixed cells
    for (int row = 0; row < Constants::BOARD_HEIGHT; ++row)
        for (int col = 0; col < Constants::BOARD_WIDTH; ++col)
            if (s.board[row][col].has_value())
                drawTile(col, row, tileColor(*s.board[row][col]),
                                   tileBorder(*s.board[row][col]));

    // Ghost piece — dim outline at the landing position
    if (s.ghostPiece.has_value()) {
        COLORREF base = tileColor(s.ghostPiece->type);
        // Blend tile colour toward the board background (≈25% opacity)
        COLORREF ghost = RGB(
            (GetRValue(base) * 55 + GetRValue(COL_BOARD_BG) * 200) / 255,
            (GetGValue(base) * 55 + GetGValue(COL_BOARD_BG) * 200) / 255,
            (GetBValue(base) * 55 + GetBValue(COL_BOARD_BG) * 200) / 255);
        for (const auto& blk : s.ghostPiece->blocks) {
            if (blk.y >= 0) {
                // Draw a hollow outline tile (no fill, just border rect)
                int x = layout.boardOX + blk.x * layout.tile + layout.border;
                int y = layout.boardOY + blk.y * layout.tile + layout.border;
                int sz = layout.tile - layout.border * 2;
                fillRect(x, y, sz, sz, ghost);
                drawRect(x, y, sz, sz, tileBorder(s.ghostPiece->type), 1);
            }
        }
    }

    // Active piece (drawn on top of ghost)
    if (s.activePiece.has_value()) {
        COLORREF fill  = tileColor (s.activePiece->type);
        COLORREF bevel = tileBorder(s.activePiece->type);
        for (const auto& blk : s.activePiece->blocks)
            if (blk.y >= 0) drawTile(blk.x, blk.y, fill, bevel);
    }
}

// ---------------------------------------------------------------------------
// HUD
// ---------------------------------------------------------------------------
void GdiRenderer::paintHud(const GameSnapshot& s) {
    const int t  = layout.tile;
    int px = layout.panelOX;
    int py = layout.boardOY;

    drawText(px, py, "BLIX", hFontLarge, COL_TEXT);
    py += layout.fontLarge + t / 2;

    auto block = [&](const std::string& label, int value) {
        drawText(px, py, label, hFontSmall, COL_TEXT_DIM);
        py += layout.fontSmall + 2;
        drawText(px, py, std::to_string(value), hFontLarge, COL_TEXT);
        py += layout.fontLarge + t / 2;
    };

    block("SCORE", s.score);
    block("LEVEL", s.level);
    block("LINES", s.linesCleared);
}

// ---------------------------------------------------------------------------
// Next-piece preview
// ---------------------------------------------------------------------------
void GdiRenderer::paintNextPiece(const GameSnapshot& s) {
    const int t  = layout.tile;
    int px = layout.panelOX;

    // Position below the HUD blocks (title + 3 blocks × ~3 tile-heights each)
    int py = layout.boardOY + layout.fontLarge + t / 2
             + 3 * (layout.fontSmall + 2 + layout.fontLarge + t / 2);

    drawText(px, py, "NEXT", hFontSmall, COL_TEXT_DIM);
    py += layout.fontSmall + 4;

    int psz = layout.previewSz;
    int gw  = 4 * psz;
    int gh  = 4 * psz;
    fillRect(px, py, gw, gh, COL_BOARD_BG);
    drawRect(px - 1, py - 1, gw + 2, gh + 2, COL_BORDER, 1);

    auto shape = previewShape(s.nextPiece);
    COLORREF fill  = tileColor (s.nextPiece);
    COLORREF bevel = tileBorder(s.nextPiece);
    for (const auto& blk : shape) {
        int tx = px + blk.x * psz + 1;
        int ty = py + blk.y * psz + 1;
        int sz = psz - 2;
        fillRect(tx, ty, sz, sz, fill);
        drawRect(tx, ty, sz, sz, bevel, 1);
    }

    // Controls hint, anchored to board bottom
    int hintY = layout.boardOY + Constants::BOARD_HEIGHT * t - t * 3;
    int lh    = layout.fontSmall + 4;
    drawText(px, hintY,         "\x1B\x1A  Move",     hFontSmall, COL_TEXT_DIM);
    drawText(px, hintY + lh,    "\x18  Rotate",       hFontSmall, COL_TEXT_DIM);
    drawText(px, hintY + lh*2,  "Dn  Soft drop",      hFontSmall, COL_TEXT_DIM);
    drawText(px, hintY + lh*3,  "Spc Hard drop",      hFontSmall, COL_TEXT_DIM);
    drawText(px, hintY + lh*4,  "Esc Pause",          hFontSmall, COL_TEXT_DIM);
}

// ---------------------------------------------------------------------------
// Overlays
// ---------------------------------------------------------------------------
void GdiRenderer::paintPauseOverlay() {
    int bx = layout.boardOX;
    int by = layout.boardOY;
    int bw = Constants::BOARD_WIDTH  * layout.tile;
    int bh = Constants::BOARD_HEIGHT * layout.tile;

    int ow = layout.tile * 7;
    int oh = layout.tile * 3;
    int ox = bx + (bw - ow) / 2;
    int oy = by + (bh - oh) / 2;

    fillRect(ox, oy, ow, oh, COL_OVERLAY);
    drawRect(ox, oy, ow, oh, COL_BORDER, 2);

    int cx = ox + ow / 2;
    drawText(cx, oy + layout.tile / 2,
             "PAUSED", hFontLarge, COL_TEXT, TA_CENTER);
    drawText(cx, oy + layout.tile / 2 + layout.fontLarge + 4,
             "Esc / P to resume", hFontSmall, COL_TEXT_DIM, TA_CENTER);
}

void GdiRenderer::paintGameOverOverlay(const GameSnapshot& s) {
    int bx = layout.boardOX;
    int by = layout.boardOY;
    int bw = Constants::BOARD_WIDTH  * layout.tile;
    int bh = Constants::BOARD_HEIGHT * layout.tile;

    int ow = layout.tile * 9;
    int oh = layout.tile * 6;
    int ox = bx + (bw - ow) / 2;
    int oy = by + (bh - oh) / 2;

    fillRect(ox, oy, ow, oh, COL_OVERLAY);
    drawRect(ox, oy, ow, oh, COL_BORDER, 2);

    int cx  = ox + ow / 2;
    int ty  = oy + layout.tile / 2;
    int lh  = layout.fontSmall + 6;
    int lhL = layout.fontLarge + 8;

    drawText(cx, ty, "GAME OVER", hFontLarge, COL_TEXT, TA_CENTER); ty += lhL;

    std::string scoreStr = "Score: " + std::to_string(s.score);
    drawText(cx, ty, scoreStr, hFontSmall, COL_TEXT, TA_CENTER); ty += lh;

    bool newRecord  = (s.score > 0 && s.score >= s.highScore);
    std::string hsStr = "Best:  " + std::to_string(s.highScore);
    if (newRecord) hsStr += "  *NEW*";
    drawText(cx, ty, hsStr, hFontSmall,
             newRecord ? COL_GOLD : COL_TEXT_DIM, TA_CENTER); ty += lh + layout.tile / 2;

    drawText(cx, ty, "Enter / Space : Menu", hFontSmall, COL_TEXT_DIM, TA_CENTER); ty += lh;
    drawText(cx, ty, "Escape        : Quit", hFontSmall, COL_TEXT_DIM, TA_CENTER);
}

// ---------------------------------------------------------------------------
// Drawing primitives
// ---------------------------------------------------------------------------
void GdiRenderer::drawTile(int col, int row, COLORREF fill, COLORREF bevel) {
    const int b  = layout.border;
    const int x  = layout.boardOX + col * layout.tile + b;
    const int y  = layout.boardOY + row * layout.tile + b;
    const int s  = layout.tile - b * 2;

    fillRect(x, y, s, s, fill);

    // Lighter top-left bevel
    COLORREF light = RGB(
        std::min(255, GetRValue(fill) + 60),
        std::min(255, GetGValue(fill) + 60),
        std::min(255, GetBValue(fill) + 60));

    HPEN hPen = CreatePen(PS_SOLID, 1, light);
    HPEN hOld = static_cast<HPEN>(SelectObject(hdcMem, hPen));
    MoveToEx(hdcMem, x,     y,     nullptr); LineTo(hdcMem, x + s, y);
    MoveToEx(hdcMem, x,     y,     nullptr); LineTo(hdcMem, x,     y + s);
    SelectObject(hdcMem, hOld); DeleteObject(hPen);

    // Darker bottom-right bevel
    hPen = CreatePen(PS_SOLID, 1, bevel);
    hOld = static_cast<HPEN>(SelectObject(hdcMem, hPen));
    MoveToEx(hdcMem, x,       y + s - 1, nullptr); LineTo(hdcMem, x + s, y + s - 1);
    MoveToEx(hdcMem, x + s - 1, y,       nullptr); LineTo(hdcMem, x + s - 1, y + s);
    SelectObject(hdcMem, hOld); DeleteObject(hPen);
}

void GdiRenderer::fillRect(int x, int y, int w, int h, COLORREF color) {
    RECT r = { x, y, x + w, y + h };
    HBRUSH hBr = CreateSolidBrush(color);
    FillRect(hdcMem, &r, hBr);
    DeleteObject(hBr);
}

void GdiRenderer::drawRect(int x, int y, int w, int h, COLORREF color, int thick) {
    HPEN hPen   = CreatePen(PS_SOLID, thick, color);
    HPEN hOld   = static_cast<HPEN>(SelectObject(hdcMem, hPen));
    HBRUSH hOldBr = static_cast<HBRUSH>(SelectObject(hdcMem, GetStockObject(NULL_BRUSH)));
    Rectangle(hdcMem, x, y, x + w, y + h);
    SelectObject(hdcMem, hOld);
    SelectObject(hdcMem, hOldBr);
    DeleteObject(hPen);
}

void GdiRenderer::drawText(int x, int y, const std::string& text,
                           HFONT font, COLORREF color, UINT align) {
    if (!hdcMem || text.empty()) return;
    HFONT hOld = static_cast<HFONT>(SelectObject(hdcMem, font ? font : hFontSmall));
    SetTextColor(hdcMem, color);
    SetBkMode   (hdcMem, TRANSPARENT);
    SetTextAlign(hdcMem, align | TA_TOP);

    int len  = static_cast<int>(text.size());
    int wlen = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), len, nullptr, 0);
    std::wstring wtext(wlen, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.c_str(), len, wtext.data(), wlen);
    TextOutW(hdcMem, x, y, wtext.c_str(), wlen);
    SelectObject(hdcMem, hOld);
}

// ---------------------------------------------------------------------------
// Preview shape helper (rotation 0 for each type)
// ---------------------------------------------------------------------------
std::array<Position, 4> GdiRenderer::previewShape(TetrominoType t) {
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
