#ifndef MAINWINDOWLOGIC_H
#define MAINWINDOWLOGIC_H

#include "win32util.h"
#include "D2BrushToolkit.hpp"

// C++ Header files
#include <string>

//TicTacToe core library
#include <gamemodel.h>
#include <gridgeometry.h>
#include <gamesetup.h>

#include "startscreen.h"

class MainWindowLogic
{
    MainWindowLogic() = delete;
    explicit MainWindowLogic(HWND m_hwnd);
    HWND m_hwnd;

    direct2d::D2BrushToolkit brush_toolkit;


    enum class Screen { Start, Playing };
    Screen screen = Screen::Start;
    GameSetup setup;                          // remembered between games
    std::unique_ptr<StartScreen> startScreen;
    std::unique_ptr<GameModel> model;         // only while Playing
    std::unique_ptr<GridGeometry> geometry;   // built from the model's grid, so the two always agree
    bool cursorVisible = true;   // keyboard cursor: hidden by a mouse click on the board, shown again by a key press

    void updateTitle();
    void handlePosition(Position p);
    // Shows the result of a model operation, or the error it ended with.
    void handleResult(const std::expected<TurnResult, GameError>& result);
public:
    static auto Create(HWND m_hwnd) -> std::expected<std::unique_ptr<MainWindowLogic>, Win32Error>;

    void CalculateLayout();
    void OnPaint();
    void OnResize();

    void OnKeyPressUp();
    void OnKeyPressDown();
    void OnKeyPressLeft();
    void OnKeyPressRight();
    void OnKeyPressPlace();

    [[nodiscard]] bool OnStartScreen() const { return screen == Screen::Start; }
    bool OnEraseBackground(HDC dc);
    bool OnStartScreenCommand(WORD id, WORD code);   // false: not ours
    void OnStartGame();
    void OnBackToMenu();

    void OnMouseMove(int positionX, int positionY);
    void OnMouseClick(int positionX, int positionY);

};

#endif // MAINWINDOWLOGIC_H