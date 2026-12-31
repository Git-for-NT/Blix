#include "TetrisApplication.h"
#include "TetrisGame.h"
#include "CombinedInputHandler.h"
#include "WindowsInputHandler.h"
#include "ControllerInputHandler.h"
#include "FileConfigManager.h"
#include "ConsoleRenderer.h"
#include "GdiRenderer.h"
#include <iostream>
#include <stdexcept>
#include <memory>

// ---------------------------------------------------------------------------
// Console sizing constants  (used only for the text renderer path)
// ---------------------------------------------------------------------------
static constexpr SHORT CONSOLE_BUFFER_WIDTH  = 80;
static constexpr SHORT CONSOLE_BUFFER_HEIGHT = 32;

// ---------------------------------------------------------------------------
// Static instance pointer (used by the signal handler)
// ---------------------------------------------------------------------------
TetrisApplication* TetrisApplication::s_instance = nullptr;

// ---------------------------------------------------------------------------
// Construction / Destruction
// ---------------------------------------------------------------------------

TetrisApplication::TetrisApplication()
    : game(nullptr)
{
    s_instance = this;
}

TetrisApplication::~TetrisApplication() {
    delete game;
    game       = nullptr;
    s_instance = nullptr;
}

// ---------------------------------------------------------------------------
// Public entry point
// ---------------------------------------------------------------------------

void TetrisApplication::run() {
    // 1. Ask the player which renderer they want.
    RendererChoice choice = promptRendererChoice();

    // 2. Register the signal handler regardless of renderer choice.
    SetConsoleCtrlHandler(consoleCtrlHandler, TRUE);

    // 3. Build the chosen renderer and configure the environment.
    if (choice == RendererChoice::Console) {
        setupConsole();
        renderer = std::make_unique<ConsoleRenderer>();
    } else {
        // Hide the console — the GDI window is the game surface.
        ShowWindow(GetConsoleWindow(), SW_HIDE);
        renderer = std::make_unique<GdiRenderer>();
    }

    // 4. Build the input stack.
    auto combined = std::make_unique<CombinedInputHandler>();
    combined->addHandler(std::make_unique<WindowsInputHandler>());
    combined->addHandler(std::make_unique<ControllerInputHandler>());

    // 5. Build the config manager.
    FileConfigManager configManager;

    // 6. Create and run the game.
    game = new TetrisGame(*combined, configManager, *renderer);
    game->run();
}

// ---------------------------------------------------------------------------
// Renderer selection prompt
// ---------------------------------------------------------------------------

TetrisApplication::RendererChoice TetrisApplication::promptRendererChoice() {
    ShowWindow(GetConsoleWindow(), SW_SHOWNORMAL);
    SetConsoleTitleA("Blix - Select Renderer");

    std::cout << "\n";
    std::cout << "  +--------------------------+\n";
    std::cout << "  |         B L I X          |\n";
    std::cout << "  |      Select Renderer     |\n";
    std::cout << "  +--------------------------+\n\n";
    std::cout << "  [1]  Text     (console)\n";
    std::cout << "  [2]  Graphics (GDI window)\n\n";
    std::cout << "  Choice: ";
    std::cout.flush();

    HANDLE hIn = GetStdHandle(STD_INPUT_HANDLE);
    FlushConsoleInputBuffer(hIn);

    while (true) {
        INPUT_RECORD rec;
        DWORD read = 0;
        if (!ReadConsoleInputA(hIn, &rec, 1, &read)) break;
        if (rec.EventType != KEY_EVENT || !rec.Event.KeyEvent.bKeyDown) continue;

        char ch = rec.Event.KeyEvent.uChar.AsciiChar;
        if (ch == '1') { std::cout << "1\n"; return RendererChoice::Console; }
        if (ch == '2') { std::cout << "2\n"; return RendererChoice::Gdi;     }
    }
    return RendererChoice::Console;   // fallback
}

// ---------------------------------------------------------------------------
// Console configuration  (text renderer path only)
// ---------------------------------------------------------------------------

void TetrisApplication::setupConsole() {
    setWindowTitle(L"Blix");
    setConsoleBufferAndWindowSize(CONSOLE_BUFFER_WIDTH, CONSOLE_BUFFER_HEIGHT);
    hideCursor();
}

void TetrisApplication::setWindowTitle(const std::wstring& title) {
    SetConsoleTitleW(title.c_str());
}

void TetrisApplication::setConsoleBufferAndWindowSize(SHORT bufferWidth, SHORT bufferHeight) {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut == INVALID_HANDLE_VALUE) return;

    SMALL_RECT minWindow = { 0, 0, 1, 1 };
    SetConsoleWindowInfo(hOut, TRUE, &minWindow);

    COORD bufSize = { bufferWidth, bufferHeight };
    SetConsoleScreenBufferSize(hOut, bufSize);

    SMALL_RECT windowRect = {
        0, 0,
        static_cast<SHORT>(bufferWidth  - 1),
        static_cast<SHORT>(bufferHeight - 1)
    };
    SetConsoleWindowInfo(hOut, TRUE, &windowRect);
}

void TetrisApplication::hideCursor() {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut == INVALID_HANDLE_VALUE) return;

    CONSOLE_CURSOR_INFO cursorInfo;
    if (GetConsoleCursorInfo(hOut, &cursorInfo)) {
        cursorInfo.bVisible = FALSE;
        SetConsoleCursorInfo(hOut, &cursorInfo);
    }
}

// ---------------------------------------------------------------------------
// Ctrl+C / Ctrl+Break / window-close handler
// ---------------------------------------------------------------------------

BOOL WINAPI TetrisApplication::consoleCtrlHandler(DWORD ctrlType) {
    switch (ctrlType) {
        case CTRL_C_EVENT:
        case CTRL_BREAK_EVENT:
        case CTRL_CLOSE_EVENT:
        case CTRL_LOGOFF_EVENT:
        case CTRL_SHUTDOWN_EVENT:
            return TRUE;
        default:
            return FALSE;
    }
}
