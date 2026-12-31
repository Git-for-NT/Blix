#pragma once
#include <windows.h>
#include <memory>
#include <string>

// Forward declarations
class TetrisGame;
class IRenderer;

// TetrisApplication wraps all startup setup:
//   - Asks the player which renderer to use (text or graphical)
//   - Configures the console (title, size, cursor, Ctrl+C handler)
//   - Builds the input stack and config manager
//   - Constructs the chosen IRenderer and TetrisGame, then runs the loop
class TetrisApplication {
public:
    TetrisApplication();
    ~TetrisApplication();

    void run();

private:
    // Renderer selection (console prompt before any game window opens)
    enum class RendererChoice { Console, Gdi };
    RendererChoice promptRendererChoice();

    // Console configuration helpers (used only for console renderer path)
    void setupConsole();
    void setWindowTitle(const std::wstring& title);
    void setConsoleBufferAndWindowSize(SHORT bufferWidth, SHORT bufferHeight);
    void hideCursor();

    // Ctrl+C / Ctrl+Break / CLOSE handler
    static BOOL WINAPI consoleCtrlHandler(DWORD ctrlType);
    static TetrisApplication* s_instance;

    // Owned objects — created inside run()
    std::unique_ptr<IRenderer>  renderer;
    TetrisGame*                 game;
};
