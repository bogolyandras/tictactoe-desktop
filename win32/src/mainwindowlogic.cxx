#include "mainwindowlogic.h"

MainWindowLogic::MainWindowLogic(const HWND m_hwnd) :
    m_hwnd{ m_hwnd },
    layout(35, 25),
    model(35, 25)
{}

auto MainWindowLogic::Create(const HWND m_hwnd) -> std::expected<std::unique_ptr<MainWindowLogic>, Win32Error>
{
    auto main_window_logic = std::unique_ptr<MainWindowLogic>(new MainWindowLogic(m_hwnd));
    auto init_result = direct2d::initialize_2d_brush_toolkit(&main_window_logic->brush_toolkit, m_hwnd);
    if (!init_result)
    {
        return std::unexpected(init_result.error());
    }

    main_window_logic->CalculateLayout();
    return main_window_logic;
}

void MainWindowLogic::CalculateLayout()
{
    D2D1_SIZE_F size = brush_toolkit.pRenderTarget->GetSize();
    layout.ChangeSize(size.width, size.height);
}

void MainWindowLogic::OnPaint()
{
    PAINTSTRUCT ps;
    BeginPaint(m_hwnd, &ps);

    brush_toolkit.pRenderTarget->BeginDraw();

    brush_toolkit.pRenderTarget->Clear(D2D1::ColorF(D2D1::ColorF::White));

    for (size_t i = 0; i < layout.numberOfFields; i++) {

        D2D1_RECT_F rect = D2D1::RectF(layout.fields[i].positionX,
            layout.fields[i].positionY,
            layout.fields[i].positionX + layout.commonFieldStructure.size,
            layout.fields[i].positionY + layout.commonFieldStructure.size
        );
        brush_toolkit.pRenderTarget->FillRectangle(rect, brush_toolkit.borderBrush.get());

        D2D1_SIZE_F size = brush_toolkit.pRenderTarget->GetSize();
        const float minSize = std::min(size.width, size.height);

        const float border = minSize / 400;
        const float halfBorder = minSize / 800;
        rect = D2D1::RectF(layout.fields[i].positionX + halfBorder,
            layout.fields[i].positionY + halfBorder,
            layout.fields[i].positionX + layout.commonFieldStructure.size - halfBorder,
            layout.fields[i].positionY + layout.commonFieldStructure.size - halfBorder
        );

        ID2D1SolidColorBrush* selectedBackgroundBrushP;
        if (layout.fields[i].cursorOver) {
            selectedBackgroundBrushP = brush_toolkit.cursorSelectedBackgroundBrush.get();
        }
        else if (layout.fields[i].mouseOver) {
            selectedBackgroundBrushP = brush_toolkit.mouseOverBackgroundBrush.get();
        }
        else if (model.table().fields[i].lastMove) {
            selectedBackgroundBrushP = brush_toolkit.lastMoveBackgroundBrush.get();
        }
        else if (model.table().fields[i].highlight) {
            selectedBackgroundBrushP = brush_toolkit.highLightBackgroundBrush.get();
        }
        else {
            selectedBackgroundBrushP = brush_toolkit.backgroundBrush.get();
        }

        brush_toolkit.pRenderTarget->FillRectangle(rect, selectedBackgroundBrushP);

        if (model.table().fields[i].fieldState == FieldState::Naught) {
            const float x = layout.fields[i].positionX + (layout.commonFieldStructure.size / 2.0f);
            const float y = layout.fields[i].positionY + (layout.commonFieldStructure.size / 2.0f);
            const float radius = std::min(layout.commonFieldStructure.size / 2.0f, layout.commonFieldStructure.size / 2.0f);

            D2D1_ELLIPSE ellipse = D2D1::Ellipse(D2D1::Point2F(x, y), radius, radius);
            brush_toolkit.pRenderTarget->FillEllipse(ellipse, brush_toolkit.player1Brush.get());
            ellipse = D2D1::Ellipse(D2D1::Point2F(x, y), radius * 0.8f, radius * 0.8f);
            brush_toolkit.pRenderTarget->FillEllipse(ellipse, brush_toolkit.backgroundBrush.get());
        }
        else if (model.table().fields[i].fieldState == FieldState::Cross) {
            brush_toolkit.pRenderTarget->DrawLine(
                D2D1::Point2F(layout.fields[i].positionX, layout.fields[i].positionY),
                D2D1::Point2F(layout.fields[i].positionX + layout.commonFieldStructure.size, layout.fields[i].positionY + layout.commonFieldStructure.size),
                brush_toolkit.player2Brush.get(),
                1.5f
            );

            brush_toolkit.pRenderTarget->DrawLine(
                D2D1::Point2F(layout.fields[i].positionX, layout.fields[i].positionY + layout.commonFieldStructure.size),
                D2D1::Point2F(layout.fields[i].positionX + layout.commonFieldStructure.size, layout.fields[i].positionY),
                brush_toolkit.player2Brush.get(),
                border
            );
        }
    }


    HRESULT hr = brush_toolkit.pRenderTarget->EndDraw();
    if (FAILED(hr) || hr == D2DERR_RECREATE_TARGET)
    {
        throw - 1;
    }
    EndPaint(m_hwnd, &ps);

}

void MainWindowLogic::OnResize()
{
    RECT rc;
    GetClientRect(m_hwnd, &rc);

    D2D1_SIZE_U size = D2D1::SizeU(rc.right, rc.bottom);

    brush_toolkit.pRenderTarget->Resize(size);
    CalculateLayout();
    InvalidateRect(m_hwnd, NULL, FALSE);
}

void MainWindowLogic::OnClose()
{
    std::wstring s(L"Really quit? ");
    s += std::to_wstring(times++);
    if (MessageBox(m_hwnd, s.c_str(), L"Confirmation on exit", MB_OKCANCEL) == IDOK)
    {
        DestroyWindow(m_hwnd);
    }
    // Else: User canceled. Do nothing.
}

void MainWindowLogic::OnKeyPressUp()
{
    layout.OnKeyPressUp();
}

void MainWindowLogic::OnKeyPressDown()
{
    layout.OnKeyPressDown();
}

void MainWindowLogic::OnKeyPressLeft()
{
    layout.OnKeyPressLeft();
}

void MainWindowLogic::OnKeyPressRight()
{
    layout.OnKeyPressRight();
}

void MainWindowLogic::OnKeyPressPlace()
{
    handlePosition(layout.cursorPosition);
}

void MainWindowLogic::OnNew()
{
    const auto outcome = model.newGame();
    InvalidateRect(m_hwnd, NULL, FALSE);
    reportOutcome(outcome);
}

void MainWindowLogic::OnIAmStartingTheGameChange(bool newValue)
{
    // Starts a new game if the table is untouched, letting the AI open.
    const auto outcome = model.setHumanStarts(newValue);
    InvalidateRect(m_hwnd, NULL, FALSE);
    reportOutcome(outcome);
}

void MainWindowLogic::OnMouseMove(int positionX, int positionY)
{
    layout.OnMouseMove(positionX, positionY);
}

void MainWindowLogic::OnMouseClick(int positionX, int positionY)
{
    layout.OnMouseMove(positionX, positionY);
    const auto p = layout.mousePosition();
    if (!p.has_value())
    {
        return;
    }
    handlePosition(p.value());
}

void MainWindowLogic::handlePosition(Position p)
{
    const auto result = model.placeHuman(p);
    if (!result) {
        switch (result.error()) {
        case GameError::OutOfBounds:
        case GameError::GameOver:
        case GameError::NotYourTurn:
        case GameError::CellOccupied:
            // The click was rejected and nothing changed: ignore it, like any invalid click.
            return;
        case GameError::NoMovesLeft:
            // The human's move was placed and the board is now full.
            InvalidateRect(m_hwnd, NULL, FALSE);
            break;
        }
    }
    reportOutcome(result);
}

void MainWindowLogic::reportOutcome(const std::expected<GameOutcome, GameError>& result)
{
    if (!result) {
        if (result.error() == GameError::NoMovesLeft) {
            MessageBox(m_hwnd, L"The board is full: no moves left.", L"Report on game state change", MB_OK);
        }
        return;
    }

    const GameOutcome outcome = *result;
    if (outcome == GameOutcome::HumanWon) {
        MessageBox(m_hwnd, L"You won!", L"Report on game state change", MB_OK);
    }
    else if (outcome == GameOutcome::HumanLost) {
        MessageBox(m_hwnd, L"You lost!", L"Report on game state change", MB_OK);
    }
}
