#include "GdiRenderer.h"
#include "Constants.h"
#include <string>
#include <sstream>
#include <array>

// ---------------------------------------------------------------------------
// Color palette  — one vivid fill + a darker border per piece type
// ---------------------------------------------------------------------------

COLORREF GdiRenderer::tileColor(TetrominoType type) {
    switch (type) {
        case TetrominoType::I: return RGB(0,   220, 220);  // cyan
        case TetrominoType::O: return RGB(240, 220,   0);  // yellow
        case TetrominoType::T: return RGB(180,   0, 220);  // purple
        case TetrominoType::S: return RGB(0,   200,  60);  // green
        case TetrominoType::Z: return RGB(220,  30,  30);  // red
        case TetrominoType::J: return RGB(30,   80, 220);  // blue
        case TetrominoType::L: return RGB(240, 130,   0);  // orange
        default:               return RGB(160, 160, 160);
    }
}

COLORREF GdiRenderer::tileBorder(TetrominoType type) {
    switch (type) {
        case TetrominoType::I: return RGB(0,   140, 140);
        case TetrominoType::O: return RGB(180, 160,   0);
        case TetrominoType::T: return RGB(110,   0, 150);
        case TetrominoType::S: return RGB(0,   130,  40);
        case TetrominoType::Z: return RGB(150,  10,  10);
        case TetrominoType::J: return RGB(20,   50, 160);
        case TetrominoType::L: return RGB(180,  90,   0);
        default:               return RGB(80,   80,  80);
    }
}

// ---------------------------------------------------------------------------
// Background / UI colours
// ---------------------------------------------------------------------------
static constexpr COLORREF COL_BG        = RGB(18,  18,  24);   // near-black background
static constexpr COLORREF COL_BOARD_BG  = RGB(28,  28,  36);   // slightly lighter board
static constexpr COLORREF COL_GRID      = RGB(45,  45,  58);   // faint grid lines
static constexpr COLORREF COL_BORDER    = RGB(90,  90, 120);   // board outline
static constexpr COLORREF COL_TEXT      = RGB(220, 220, 230);  // primary text
static constexpr COLORREF COL_TEXT_DIM  = RGB(130, 130, 150);  // secondary text
static constexpr COLORREF COL_OVERLAY   = RGB(10,  10,  18);   // overlay fill
static constexpr COLORREF COL_GOLD      = RGB(255, 210,  40);  // new record highlight

// ---------------------------------------------------------------------------
// Construction / Destruction
// ---------------------------------------------------------------------------

GdiRenderer::GdiRenderer() {
    // Window dimensions: board area + side panel + margins
    clientW = BOARD_OX + Constants::BOARD_WIDTH  * TILE + 20 + PANEL_W + 20;
    clientH = BOARD_OY + Constants::BOARD_HEIGHT * TILE + 40;

    if (!createWindow()) {
        MessageBoxW(nullptr, L"Failed to create GDI window.", L"Blix", MB_ICONERROR);
    }
}

GdiRenderer::~GdiRenderer() {
    if (hFontLarge) { DeleteObject(hFontLarge); hFontLarge = nullptr; }
    if (hFontSmall) { DeleteObject(hFontSmall); hFontSmall = nullptr; }
    destroyBackBuffer();
    if (hwnd) {
        DestroyWindow(hwnd);
        hwnd = nullptr;
    }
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
    RegisterClassExW(&wc);   // ignore failure — may already be registered

    // Calculate the full window rect from the desired client rect
    RECT r = { 0, 0, clientW, clientH };
    AdjustWindowRect(&r, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, FALSE);
    int winW = r.right  - r.left;
    int winH = r.bottom - r.top;

    // Centre on the primary monitor
    int screenW = GetSystemMetrics(SM_CXSCREEN);
    int screenH = GetSystemMetrics(SM_CYSCREEN);
    int posX    = (screenW - winW) / 2;
    int posY    = (screenH - winH) / 2;

    hwnd = CreateWindowExW(
        0,
        WNDCLASS_NAME,
        L"Blix",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        posX, posY, winW, winH,
        nullptr, nullptr, hInst, this   // pass 'this' for WndProc dispatch
    );

    if (!hwnd) return false;

    // Create fonts
    hFontLarge = CreateFontW(22, 0, 0, 0, FW_BOLD,   FALSE, FALSE, FALSE,
                             DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                             CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                             DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    hFontSmall = CreateFontW(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                             DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                             CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                             DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");

    createBackBuffer();

    ShowWindow(hwnd, SW_SHOWNORMAL);
    UpdateWindow(hwnd);
    return true;
}

void GdiRenderer::createBackBuffer() {
    if (!hwnd) return;
    HDC hdc = GetDC(hwnd);
    hdcMem  = CreateCompatibleDC(hdc);
    hbmMem  = CreateCompatibleBitmap(hdc, clientW, clientH);
    hbmOld  = static_cast<HBITMAP>(SelectObject(hdcMem, hbmMem));
    ReleaseDC(hwnd, hdc);
}

void GdiRenderer::destroyBackBuffer() {
    if (hdcMem) {
        SelectObject(hdcMem, hbmOld);
        DeleteObject(hbmMem);
        DeleteDC(hdcMem);
        hdcMem = nullptr;
        hbmMem = nullptr;
        hbmOld = nullptr;
    }
}

// ---------------------------------------------------------------------------
// Window procedure
// ---------------------------------------------------------------------------

LRESULT CALLBACK GdiRenderer::WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    // On WM_CREATE, stash the GdiRenderer* passed via CreateWindowEx lpParam
    if (msg == WM_CREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA,
                          reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
        return 0;
    }

    auto* self = reinterpret_cast<GdiRenderer*>(
        GetWindowLongPtrW(hwnd, GWLP_USERDATA));

    switch (msg) {
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            if (self && self->hdcMem) {
                // Blit back-buffer to screen
                BitBlt(hdc, 0, 0, self->clientW, self->clientH,
                       self->hdcMem, 0, 0, SRCCOPY);
            }
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_ERASEBKGND:
            return 1;   // prevent flicker — back-buffer covers everything

        case WM_CLOSE:
            ExitProcess(0);
            return 0;

        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

// ---------------------------------------------------------------------------
// IRenderer interface — caching layer
// ---------------------------------------------------------------------------

void GdiRenderer::clear() {
    overlayPause    = false;
    overlayGameOver = false;
    showMenu        = false;
    cachedBoard     = nullptr;
    cachedPiece     = nullptr;
}

void GdiRenderer::renderBoard(const GameBoard& board) {
    cachedBoard = &board;
}

void GdiRenderer::renderTetromino(const Tetromino& tetromino) {
    cachedPiece = &tetromino;
}

void GdiRenderer::renderScore(const ScoreSystem& score) {
    cachedScore = score.getScore();
    cachedLevel = score.getLevel();
    cachedLines = score.getLinesCleared();
}

void GdiRenderer::renderNextPiece(TetrominoType type) {
    cachedNext = type;
    // renderNextPiece is always the last render* call per playing frame —
    // compose the full frame here so present() just blits.
    if (cachedBoard && hdcMem) {
        paintFrame();
        cachedPiece = nullptr;   // consumed
    }
}

void GdiRenderer::renderPauseOverlay() {
    overlayPause = true;
    if (hdcMem) paintFrame();
}

void GdiRenderer::renderGameOverOverlay(int finalScore, int highScore) {
    overlayGameOver = true;
    overlayScore    = finalScore;
    overlayHigh     = highScore;
    if (hdcMem) paintFrame();
}

void GdiRenderer::renderMenu() {
    showMenu = true;
    if (hdcMem) paintFrame();
}

void GdiRenderer::present() {
    if (!hwnd || !hdcMem) return;
    processMessages();

    // Blit back-buffer → screen
    HDC hdc = GetDC(hwnd);
    BitBlt(hdc, 0, 0, clientW, clientH, hdcMem, 0, 0, SRCCOPY);
    ReleaseDC(hwnd, hdc);
}

void GdiRenderer::setHighScore(int highScore) {
    cachedHighScore = highScore;
}

// ---------------------------------------------------------------------------
// Message pump (non-blocking)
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
// Frame composition — routes to the right paint path
// ---------------------------------------------------------------------------

void GdiRenderer::paintFrame() {
    if (!hdcMem) return;

    // Fill background
    fillRect(0, 0, clientW, clientH, COL_BG);

    if (showMenu) {
        paintMenuScreen();
        return;
    }

    paintBoard();
    paintHud();
    paintNextPiece();

    if (overlayPause)    paintPauseOverlay();
    if (overlayGameOver) paintGameOverOverlay();
}

// ---------------------------------------------------------------------------
// Board painting
// ---------------------------------------------------------------------------

void GdiRenderer::paintBoard() {
    // Board outer border
    int bx = BOARD_OX;
    int by = BOARD_OY;
    int bw = Constants::BOARD_WIDTH  * TILE;
    int bh = Constants::BOARD_HEIGHT * TILE;

    fillRect(bx, by, bw, bh, COL_BOARD_BG);
    drawRect(bx - 2, by - 2, bw + 4, bh + 4, COL_BORDER, 2);

    // Draw faint grid lines
    HPEN hPenGrid  = CreatePen(PS_SOLID, 1, COL_GRID);
    HPEN hPenOld   = static_cast<HPEN>(SelectObject(hdcMem, hPenGrid));
    for (int col = 1; col < Constants::BOARD_WIDTH; ++col) {
        int x = bx + col * TILE;
        MoveToEx(hdcMem, x, by, nullptr);
        LineTo  (hdcMem, x, by + bh);
    }
    for (int row = 1; row < Constants::BOARD_HEIGHT; ++row) {
        int y = by + row * TILE;
        MoveToEx(hdcMem, bx,       y, nullptr);
        LineTo  (hdcMem, bx + bw,  y);
    }
    SelectObject(hdcMem, hPenOld);
    DeleteObject(hPenGrid);

    if (!cachedBoard) return;

    // Fixed board cells
    for (int row = 0; row < Constants::BOARD_HEIGHT; ++row) {
        for (int col = 0; col < Constants::BOARD_WIDTH; ++col) {
            auto cell = cachedBoard->getCell(col, row);
            if (cell.has_value()) {
                drawTile(col, row, tileColor(cell.value()), tileBorder(cell.value()));
            }
        }
    }

    // Active piece
    if (cachedPiece) {
        COLORREF fill   = tileColor(cachedPiece->type);
        COLORREF border = tileBorder(cachedPiece->type);
        for (const auto& blk : cachedPiece->getBlockPositions()) {
            if (blk.y >= 0) {
                drawTile(blk.x, blk.y, fill, border);
            }
        }
    }
}

// ---------------------------------------------------------------------------
// HUD painting  (right panel)
// ---------------------------------------------------------------------------

void GdiRenderer::paintHud() {
    int px = PANEL_OX;
    int py = BOARD_OY;

    // Title
    drawText(px, py, "BLIX", hFontLarge, COL_TEXT);
    py += 36;

    // Score / Level / Lines blocks
    auto block = [&](const std::string& label, int value) {
        drawText(px, py, label, hFontSmall, COL_TEXT_DIM);
        py += 18;
        std::string val = std::to_string(value);
        drawText(px, py, val, hFontLarge, COL_TEXT);
        py += 32;
    };

    block("SCORE", cachedScore);
    block("LEVEL", cachedLevel);
    block("LINES", cachedLines);

    // Controls hint at bottom
    int hintY = BOARD_OY + Constants::BOARD_HEIGHT * TILE - 80;
    drawText(px, hintY,      "\x1B \x1A  Move",       hFontSmall, COL_TEXT_DIM);
    drawText(px, hintY + 18, "\x18  Rotate",          hFontSmall, COL_TEXT_DIM);
    drawText(px, hintY + 36, "Dn  Soft drop",         hFontSmall, COL_TEXT_DIM);
    drawText(px, hintY + 54, "Spc Hard drop",         hFontSmall, COL_TEXT_DIM);
    drawText(px, hintY + 72, "Esc Pause",             hFontSmall, COL_TEXT_DIM);
}

// ---------------------------------------------------------------------------
// Next-piece preview
// ---------------------------------------------------------------------------

void GdiRenderer::paintNextPiece() {
    int px  = PANEL_OX;
    int py  = BOARD_OY + 180;   // below score/level/lines blocks

    drawText(px, py, "NEXT", hFontSmall, COL_TEXT_DIM);
    py += 20;

    // 4×4 preview grid background
    int gridW = 4 * PREVIEW_SZ;
    int gridH = 4 * PREVIEW_SZ;
    fillRect(px, py, gridW, gridH, COL_BOARD_BG);
    drawRect(px - 1, py - 1, gridW + 2, gridH + 2, COL_BORDER, 1);

    // Build shape at rotation 0 (same data as ConsoleRenderer::getPreviewShape)
    std::array<Position, 4> shape;
    switch (cachedNext) {
        case TetrominoType::I: shape = {Position{0,1},{1,1},{2,1},{3,1}}; break;
        case TetrominoType::O: shape = {Position{1,1},{2,1},{1,2},{2,2}}; break;
        case TetrominoType::T: shape = {Position{1,0},{0,1},{1,1},{2,1}}; break;
        case TetrominoType::S: shape = {Position{1,0},{2,0},{0,1},{1,1}}; break;
        case TetrominoType::Z: shape = {Position{0,0},{1,0},{1,1},{2,1}}; break;
        case TetrominoType::J: shape = {Position{0,0},{0,1},{1,1},{2,1}}; break;
        case TetrominoType::L: shape = {Position{2,0},{0,1},{1,1},{2,1}}; break;
        default:               shape = {Position{0,0},{1,0},{2,0},{3,0}}; break;
    }

    COLORREF fill   = tileColor(cachedNext);
    COLORREF border = tileBorder(cachedNext);

    for (const auto& blk : shape) {
        int tx = px + blk.x * PREVIEW_SZ + 1;
        int ty = py + blk.y * PREVIEW_SZ + 1;
        int sz = PREVIEW_SZ - 2;
        fillRect(tx, ty, sz, sz, fill);
        drawRect(tx, ty, sz, sz, border, 1);
    }
}

// ---------------------------------------------------------------------------
// Pause overlay
// ---------------------------------------------------------------------------

void GdiRenderer::paintPauseOverlay() {
    int bx = BOARD_OX;
    int by = BOARD_OY;
    int bw = Constants::BOARD_WIDTH  * TILE;
    int bh = Constants::BOARD_HEIGHT * TILE;

    // Semi-transparent effect: draw a dark rect over the board
    int ow = 180, oh = 60;
    int ox = bx + (bw - ow) / 2;
    int oy = by + (bh - oh) / 2;

    fillRect(ox, oy, ow, oh, COL_OVERLAY);
    drawRect(ox, oy, ow, oh, COL_BORDER, 2);

    // Centred text
    int tx = ox + ow / 2;
    drawText(tx, oy + 10, "PAUSED", hFontLarge, COL_TEXT, TA_CENTER);
    drawText(tx, oy + 36, "Esc / P to resume", hFontSmall, COL_TEXT_DIM, TA_CENTER);
}

// ---------------------------------------------------------------------------
// Game-over overlay
// ---------------------------------------------------------------------------

void GdiRenderer::paintGameOverOverlay() {
    int bx = BOARD_OX;
    int by = BOARD_OY;
    int bw = Constants::BOARD_WIDTH  * TILE;
    int bh = Constants::BOARD_HEIGHT * TILE;

    int ow = 230, oh = 150;
    int ox = bx + (bw - ow) / 2;
    int oy = by + (bh - oh) / 2;

    fillRect(ox, oy, ow, oh, COL_OVERLAY);
    drawRect(ox, oy, ow, oh, COL_BORDER, 2);

    int cx = ox + ow / 2;
    int ty = oy + 10;

    drawText(cx, ty,       "GAME OVER",                       hFontLarge, COL_TEXT,     TA_CENTER);
    ty += 30;

    std::string scoreStr = "Score: " + std::to_string(overlayScore);
    drawText(cx, ty, scoreStr, hFontSmall, COL_TEXT, TA_CENTER);
    ty += 22;

    bool newRecord = (overlayScore > 0 && overlayScore >= overlayHigh);
    std::string hsStr = "Best:  " + std::to_string(overlayHigh);
    if (newRecord) hsStr += "  *NEW*";
    drawText(cx, ty, hsStr, hFontSmall, newRecord ? COL_GOLD : COL_TEXT_DIM, TA_CENTER);
    ty += 30;

    drawText(cx, ty,      "Enter / Space  : Menu",  hFontSmall, COL_TEXT_DIM, TA_CENTER);
    ty += 18;
    drawText(cx, ty,      "Escape         : Quit",  hFontSmall, COL_TEXT_DIM, TA_CENTER);
}

// ---------------------------------------------------------------------------
// Menu screen
// ---------------------------------------------------------------------------

void GdiRenderer::paintMenuScreen() {
    int cx = clientW / 2;
    int cy = clientH / 2;

    int bw = 300, bh = 240;
    int bx = cx - bw / 2;
    int by = cy - bh / 2;

    fillRect(bx, by, bw, bh, COL_OVERLAY);
    drawRect(bx, by, bw, bh, COL_BORDER, 2);

    int ty = by + 20;
    drawText(cx, ty, "B L I X",          hFontLarge, COL_TEXT, TA_CENTER);  ty += 28;
    drawText(cx, ty, "Tetris Clone",      hFontSmall, COL_TEXT_DIM, TA_CENTER);  ty += 36;

    std::string hsStr = "Best: " + std::to_string(cachedHighScore);
    drawText(cx, ty, hsStr,              hFontSmall, COL_GOLD, TA_CENTER);  ty += 36;

    drawText(cx, ty, "Enter / Space",    hFontSmall, COL_TEXT, TA_CENTER);  ty += 18;
    drawText(cx, ty, "to play",          hFontSmall, COL_TEXT_DIM, TA_CENTER);  ty += 30;

    drawText(cx, ty, "Escape to quit",   hFontSmall, COL_TEXT_DIM, TA_CENTER);
}

// ---------------------------------------------------------------------------
// Drawing primitives
// ---------------------------------------------------------------------------

void GdiRenderer::drawTile(int col, int row, COLORREF fill, COLORREF border) {
    int x = BOARD_OX + col * TILE + BORDER;
    int y = BOARD_OY + row * TILE + BORDER;
    int s = TILE - BORDER * 2;

    fillRect(x, y, s, s, fill);

    // Simple 3-D bevel: lighter top-left, darker bottom-right
    COLORREF light = RGB(
        min(255, GetRValue(fill) + 60),
        min(255, GetGValue(fill) + 60),
        min(255, GetBValue(fill) + 60));
    COLORREF dark  = border;

    // Top edge
    HPEN hPen  = CreatePen(PS_SOLID, 1, light);
    HPEN hOld  = static_cast<HPEN>(SelectObject(hdcMem, hPen));
    MoveToEx(hdcMem, x,       y,     nullptr);
    LineTo  (hdcMem, x + s,   y);
    // Left edge
    MoveToEx(hdcMem, x,       y,     nullptr);
    LineTo  (hdcMem, x,       y + s);
    SelectObject(hdcMem, hOld);
    DeleteObject(hPen);

    // Bottom + right edges (darker)
    hPen = CreatePen(PS_SOLID, 1, dark);
    hOld = static_cast<HPEN>(SelectObject(hdcMem, hPen));
    MoveToEx(hdcMem, x,       y + s - 1, nullptr);
    LineTo  (hdcMem, x + s,   y + s - 1);
    MoveToEx(hdcMem, x + s - 1, y,       nullptr);
    LineTo  (hdcMem, x + s - 1, y + s);
    SelectObject(hdcMem, hOld);
    DeleteObject(hPen);
}

void GdiRenderer::drawPreviewTile(int px, int py, COLORREF fill) {
    fillRect(px + 1, py + 1, PREVIEW_SZ - 2, PREVIEW_SZ - 2, fill);
}

void GdiRenderer::fillRect(int x, int y, int w, int h, COLORREF color) {
    RECT r = { x, y, x + w, y + h };
    HBRUSH hBr = CreateSolidBrush(color);
    FillRect(hdcMem, &r, hBr);
    DeleteObject(hBr);
}

void GdiRenderer::drawRect(int x, int y, int w, int h, COLORREF color, int thickness) {
    HPEN hPen = CreatePen(PS_SOLID, thickness, color);
    HPEN hOld = static_cast<HPEN>(SelectObject(hdcMem, hPen));
    HBRUSH hOldBr = static_cast<HBRUSH>(SelectObject(hdcMem, GetStockObject(NULL_BRUSH)));
    Rectangle(hdcMem, x, y, x + w, y + h);
    SelectObject(hdcMem, hOld);
    SelectObject(hdcMem, hOldBr);
    DeleteObject(hPen);
}

void GdiRenderer::drawText(int x, int y, const std::string& text,
                           HFONT font, COLORREF color, UINT align) {
    if (!hdcMem || text.empty()) return;

    HFONT hOldFont = static_cast<HFONT>(SelectObject(hdcMem, font ? font : hFontSmall));
    SetTextColor(hdcMem, color);
    SetBkMode   (hdcMem, TRANSPARENT);
    SetTextAlign(hdcMem, align | TA_TOP);

    // Convert narrow string to wide for TextOutW
    int len  = static_cast<int>(text.size());
    int wlen = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), len, nullptr, 0);
    std::wstring wtext(wlen, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.c_str(), len, wtext.data(), wlen);

    TextOutW(hdcMem, x, y, wtext.c_str(), wlen);

    SelectObject(hdcMem, hOldFont);
}
