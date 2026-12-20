#ifndef STARTSCREEN_H
#define STARTSCREEN_H

#include "win32util.h"

#include <gamesetup.h>

// The start screen: real child controls of the main window (mode radio buttons, width and
// height spinners, "I start" checkbox, Start button). Shown instead of the board; the main
// window forwards WM_COMMAND to onCommand and calls layout() when it is resized.
class StartScreen
{
    HWND m_parent;
    HWND m_mode[3] = {};
    HWND m_widthLabel = nullptr;
    HWND m_width = nullptr;
    HWND m_widthSpin = nullptr;
    HWND m_heightLabel = nullptr;
    HWND m_height = nullptr;
    HWND m_heightSpin = nullptr;
    HWND m_hint = nullptr;
    HWND m_humanStarts = nullptr;
    HWND m_go = nullptr;
    HWND m_heading = nullptr;
    HFONT m_font = nullptr;
    UINT m_dpi = 0;
    bool m_visible = true;
    GameSetup m_setup;

    void applySetup();           // setup -> controls (ranges, values, enabled state)
    void updateFont();

public:
    explicit StartScreen(HWND parent) : m_parent(parent) {}
    ~StartScreen();
    StartScreen(const StartScreen&) = delete;
    StartScreen& operator=(const StartScreen&) = delete;

    [[nodiscard]] bool create(const GameSetup& initial);
    void show(bool visible);
    void layout();
    [[nodiscard]] HWND startButton() const { return m_go; }

    // Handles a WM_COMMAND from one of the controls; false if it is not a start screen one.
    bool onCommand(WORD id, WORD code);

    // The setup as shown, with a typed size clamped (and written back into the controls).
    [[nodiscard]] GameSetup read();
};

#endif // STARTSCREEN_H
