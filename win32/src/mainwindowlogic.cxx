#include "mainwindowlogic.h"

namespace {

constexpr int FieldsX = 35;
constexpr int FieldsY = 25;

std::wstring toWide(const std::string& text)
{
    if (text.empty()) {
        return {};
    }
    const int length = MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
    std::wstring wide(length, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), wide.data(), length);
    return wide;
}

}

MainWindowLogic::MainWindowLogic(const HWND m_hwnd) :
    m_hwnd{ m_hwnd },
    model(FieldsX, FieldsY),
    geometry(model.board().grid())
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
    geometry.changeSize(size.width, size.height);
}

void MainWindowLogic::OnPaint()
{
    PAINTSTRUCT ps;
    BeginPaint(m_hwnd, &ps);

    brush_toolkit.pRenderTarget->BeginDraw();

    brush_toolkit.pRenderTarget->Clear(D2D1::ColorF(D2D1::ColorF::White));

    const Board& board = model.board();
    const Grid& grid = board.grid();
    const std::optional<Move> lastMove = board.lastMove();
    const std::optional<Position> hovered = geometry.hovered();
    const D2D1_SIZE_F targetSize = brush_toolkit.pRenderTarget->GetSize();
    const float minSize = std::min(targetSize.width, targetSize.height);
    const float border = minSize / 400;
    const float halfBorder = minSize / 800;

    for (size_t i = 0; i < grid.cellCount(); i++) {
        const Position position = grid.position(i);
        const CellRect cell = geometry.cellRect(position);

        D2D1_RECT_F rect = D2D1::RectF(cell.x, cell.y, cell.x + cell.size, cell.y + cell.size);
        brush_toolkit.pRenderTarget->FillRectangle(rect, brush_toolkit.borderBrush.get());

        rect = D2D1::RectF(cell.x + halfBorder, cell.y + halfBorder,
            cell.x + cell.size - halfBorder, cell.y + cell.size - halfBorder);

        ID2D1SolidColorBrush* selectedBackgroundBrushP;
        if (geometry.cursor() == position) {
            selectedBackgroundBrushP = brush_toolkit.cursorSelectedBackgroundBrush.get();
        }
        else if (hovered == position) {
            selectedBackgroundBrushP = brush_toolkit.mouseOverBackgroundBrush.get();
        }
        else if ((lastMove && lastMove->position == position)) {
            selectedBackgroundBrushP = brush_toolkit.lastMoveBackgroundBrush.get();
        }
        else if (board.isWinningCell(i)) {
            selectedBackgroundBrushP = brush_toolkit.highLightBackgroundBrush.get();
        }
        else {
            selectedBackgroundBrushP = brush_toolkit.backgroundBrush.get();
        }

        brush_toolkit.pRenderTarget->FillRectangle(rect, selectedBackgroundBrushP);

        if (board.cellAt(i) == Cell::Naught) {
            const float x = cell.x + (cell.size / 2.0f);
            const float y = cell.y + (cell.size / 2.0f);
            const float radius = cell.size / 2.0f;

            D2D1_ELLIPSE ellipse = D2D1::Ellipse(D2D1::Point2F(x, y), radius, radius);
            brush_toolkit.pRenderTarget->FillEllipse(ellipse, brush_toolkit.player1Brush.get());
            ellipse = D2D1::Ellipse(D2D1::Point2F(x, y), radius * 0.8f, radius * 0.8f);
            brush_toolkit.pRenderTarget->FillEllipse(ellipse, brush_toolkit.backgroundBrush.get());
        }
        else if (board.cellAt(i) == Cell::Cross) {
            brush_toolkit.pRenderTarget->DrawLine(
                D2D1::Point2F(cell.x, cell.y),
                D2D1::Point2F(cell.x + cell.size, cell.y + cell.size),
                brush_toolkit.player2Brush.get(),
                1.5f
            );

            brush_toolkit.pRenderTarget->DrawLine(
                D2D1::Point2F(cell.x, cell.y + cell.size),
                D2D1::Point2F(cell.x + cell.size, cell.y),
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
    geometry.moveCursor(0, -1);
}

void MainWindowLogic::OnKeyPressDown()
{
    geometry.moveCursor(0, 1);
}

void MainWindowLogic::OnKeyPressLeft()
{
    geometry.moveCursor(-1, 0);
}

void MainWindowLogic::OnKeyPressRight()
{
    geometry.moveCursor(1, 0);
}

void MainWindowLogic::OnKeyPressPlace()
{
    handlePosition(geometry.cursor());
}

void MainWindowLogic::OnNew()
{
    handleResult(model.newGame());
}

void MainWindowLogic::OnIAmStartingTheGameChange(bool newValue)
{
    // Starts a new game if the table is untouched, letting the AI open.
    handleResult(model.setHumanStarts(newValue));
}

void MainWindowLogic::OnMouseMove(int positionX, int positionY)
{
    geometry.onMouseMove(positionX, positionY);
}

void MainWindowLogic::OnMouseClick(int positionX, int positionY)
{
    geometry.onMouseMove(positionX, positionY);
    const auto p = geometry.hovered();
    if (!p.has_value())
    {
        return;
    }
    handlePosition(p.value());
}

void MainWindowLogic::handlePosition(Position p)
{
    handleResult(model.placeHuman(p));
}

void MainWindowLogic::handleResult(const std::expected<TurnResult, GameError>& result)
{
    if (!result) {
        if (result.error().isRejectedHumanMove()) {
            // The click was rejected and nothing changed: ignore it, like any invalid click.
            return;
        }
        // The AI broke down, possibly after the human's move was placed: redraw what the
        // board holds, then report.
        InvalidateRect(m_hwnd, NULL, FALSE);
        const std::wstring message = toWide(describe(result.error()));
        MessageBox(m_hwnd, message.c_str(), L"Internal error: start a new game", MB_OK | MB_ICONERROR);
        return;
    }

    InvalidateRect(m_hwnd, NULL, FALSE);

    switch (result->outcome) {
    case GameOutcome::HumanWon:
        MessageBox(m_hwnd, L"You won!", L"Report on game state change", MB_OK);
        break;
    case GameOutcome::HumanLost:
        MessageBox(m_hwnd, L"You lost!", L"Report on game state change", MB_OK);
        break;
    case GameOutcome::Draw:
        MessageBox(m_hwnd, L"The board is full: it's a draw.", L"Report on game state change", MB_OK);
        break;
    case GameOutcome::None:
        break;
    }
}
