#include "mainwindowlogic.h"

#include <cmath>
#include <optional>

namespace {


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
    m_hwnd{ m_hwnd }
{}

auto MainWindowLogic::Create(const HWND m_hwnd) -> std::expected<std::unique_ptr<MainWindowLogic>, Win32Error>
{
    auto main_window_logic = std::unique_ptr<MainWindowLogic>(new MainWindowLogic(m_hwnd));
    auto init_result = direct2d::initialize_2d_brush_toolkit(&main_window_logic->brush_toolkit, m_hwnd);
    if (!init_result)
    {
        return std::unexpected(init_result.error());
    }

    main_window_logic->startScreen = std::make_unique<StartScreen>(m_hwnd);
    if (!main_window_logic->startScreen->create(main_window_logic->setup))
    {
        return Win32Error::fromLastError();
    }
    main_window_logic->updateTitle();
    main_window_logic->CalculateLayout();
    return main_window_logic;
}

void MainWindowLogic::CalculateLayout()
{
    D2D1_SIZE_F size = brush_toolkit.pRenderTarget->GetSize();
    if (geometry) {
        geometry->changeSize(size.width, size.height);
    }
    if (startScreen) {
        startScreen->layout();
    }
}

void MainWindowLogic::updateTitle()
{
    std::wstring title = L"TicTacToe";
    if (model) {
        const GameRules& rules = model->rules();
        title += L" - " + std::to_wstring(rules.winLength) + L" in a row, " + std::to_wstring(rules.width) + L" x "
            + std::to_wstring(rules.height);
    }
    SetWindowText(m_hwnd, title.c_str());
}

bool MainWindowLogic::OnEraseBackground(const HDC dc)
{
    // Playing: Direct2D paints everything, so erasing would only flicker.
    if (screen == Screen::Start) {
        RECT rc;
        GetClientRect(m_hwnd, &rc);
        FillRect(dc, &rc, GetSysColorBrush(COLOR_BTNFACE));
    }
    return true;
}

bool MainWindowLogic::OnStartScreenCommand(const WORD id, const WORD code)
{
    return screen == Screen::Start && startScreen->onCommand(id, code);
}

void MainWindowLogic::OnStartGame()
{
    if (screen != Screen::Start) {
        return;
    }
    setup = startScreen->read();
    try {
        model = std::make_unique<GameModel>(setup.rules());
    }
    catch (const std::invalid_argument&) {
        model.reset();
        return;   // cannot happen: GameSetup::rules() is always valid
    }
    geometry = std::make_unique<GridGeometry>(model->board().grid());
    screen = Screen::Playing;
    cursorVisible = true;
    startScreen->show(false);
    SetFocus(m_hwnd);
    updateTitle();
    CalculateLayout();
    // Applies the starting side: lets the AI open when the human does not start.
    handleResult(model->setHumanStarts(setup.humanStarts));
    InvalidateRect(m_hwnd, nullptr, TRUE);
}

void MainWindowLogic::OnBackToMenu()
{
    if (screen != Screen::Playing) {
        return;
    }
    screen = Screen::Start;
    geometry.reset();
    model.reset();
    updateTitle();
    startScreen->show(true);
    CalculateLayout();
    InvalidateRect(m_hwnd, nullptr, TRUE);
}

void MainWindowLogic::OnPaint()
{
    using namespace direct2d;

    PAINTSTRUCT ps;
    BeginPaint(m_hwnd, &ps);

    if (screen == Screen::Start) {
        // The child controls paint themselves; only the background is ours.
        FillRect(ps.hdc, &ps.rcPaint, GetSysColorBrush(COLOR_BTNFACE));
        EndPaint(m_hwnd, &ps);
        return;
    }
    const GameModel& model = *this->model;
    const GridGeometry& geometry = *this->geometry;

    ID2D1HwndRenderTarget* target = brush_toolkit.pRenderTarget.get();
    target->BeginDraw();
    target->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);

    // 1. Background
    target->Clear(D2D1::ColorF(theme::Background));

    const Board& board = model.board();
    const Grid& grid = board.grid();
    const std::optional<Move> lastMove = board.lastMove();
    const std::optional<Position> hovered = geometry.hovered();
    const Position cursor = geometry.cursor();
    const bool showCursor = cursorVisible;

    // A ring drawn inside the cell: the stroke is centred on the path, so inset by half its width.
    const auto drawRing = [&](const CellRect& cell, ID2D1SolidColorBrush* brush, const float offset) {
        const float half = theme::RingWidth / 2.0f + offset;
        target->DrawRectangle(
            D2D1::RectF(cell.x + half, cell.y + half, cell.x + cell.size - half, cell.y + cell.size - half),
            brush, theme::RingWidth);
    };

    // 2. Cell fills and highlights
    for (size_t i = 0; i < grid.cellCount(); i++) {
        const Position position = grid.position(i);
        const CellRect cell = geometry.cellRect(position);

        ID2D1SolidColorBrush* fill = brush_toolkit.cellFillBrush.get();
        if (board.isWinningCell(i)) {
            fill = brush_toolkit.winFillBrush.get();
        }
        else if (hovered == position || (showCursor && cursor == position)) {
            fill = brush_toolkit.hoverFillBrush.get();
        }
        target->FillRectangle(D2D1::RectF(cell.x, cell.y, cell.x + cell.size, cell.y + cell.size), fill);
    }

    // 3. Grid lines, snapped to half pixels so that 1px lines stay crisp
    {
        const CellRect first = geometry.cellRect({ 0, 0 });
        const float width = first.size * static_cast<float>(grid.width());
        const float height = first.size * static_cast<float>(grid.height());
        const float left = std::floor(first.x) + 0.5f;
        const float top = std::floor(first.y) + 0.5f;
        const float right = std::floor(first.x + width) + 0.5f;
        const float bottom = std::floor(first.y + height) + 0.5f;
        ID2D1SolidColorBrush* lineBrush = brush_toolkit.gridLineBrush.get();
        for (int column = 0; column <= grid.width(); column++) {
            const float x = std::floor(first.x + first.size * static_cast<float>(column)) + 0.5f;
            target->DrawLine(D2D1::Point2F(x, top), D2D1::Point2F(x, bottom), lineBrush, theme::GridLineWidth);
        }
        for (int row = 0; row <= grid.height(); row++) {
            const float y = std::floor(first.y + first.size * static_cast<float>(row)) + 0.5f;
            target->DrawLine(D2D1::Point2F(left, y), D2D1::Point2F(right, y), lineBrush, theme::GridLineWidth);
        }
    }

    // 4. Markers
    for (size_t i = 0; i < grid.cellCount(); i++) {
        const Cell mark = board.cellAt(i);
        if (mark != Cell::Naught && mark != Cell::Cross) {
            continue;
        }
        const CellRect cell = geometry.cellRect(grid.position(i));
        const float strokeWidth = cell.size * theme::MarkerStroke;

        if (mark == Cell::Naught) {
            const float radius = (cell.size * (1.0f - 2.0f * theme::MarkerInset) - strokeWidth) / 2.0f;
            const D2D1_ELLIPSE ellipse = D2D1::Ellipse(
                D2D1::Point2F(cell.x + cell.size / 2.0f, cell.y + cell.size / 2.0f), radius, radius);
            target->DrawEllipse(ellipse, brush_toolkit.naughtBrush.get(), strokeWidth);
        }
        else {
            const float inset = cell.size * theme::MarkerInset;
            const float x0 = cell.x + inset;
            const float y0 = cell.y + inset;
            const float x1 = cell.x + cell.size - inset;
            const float y1 = cell.y + cell.size - inset;
            ID2D1SolidColorBrush* brush = brush_toolkit.crossBrush.get();
            ID2D1StrokeStyle* style = brush_toolkit.roundCapStyle.get();
            target->DrawLine(D2D1::Point2F(x0, y0), D2D1::Point2F(x1, y1), brush, strokeWidth, style);
            target->DrawLine(D2D1::Point2F(x0, y1), D2D1::Point2F(x1, y0), brush, strokeWidth, style);
        }
    }

    // 5. Rings: last move, then hover and keyboard cursor on top. On the same cell the
    // last-move ring moves one ring width inward so that both stay visible.
    if (lastMove) {
        const Position p = lastMove->position;
        drawRing(geometry.cellRect(p), brush_toolkit.lastMoveRingBrush.get(),
            (hovered == p || (showCursor && cursor == p)) ? theme::RingWidth : 0.0f);
    }
    if (hovered) {
        drawRing(geometry.cellRect(*hovered), brush_toolkit.hoverRingBrush.get(), 0.0f);
    }
    if (showCursor) {
        drawRing(geometry.cellRect(cursor), brush_toolkit.hoverRingBrush.get(), 0.0f);
    }

    HRESULT hr = target->EndDraw();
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


void MainWindowLogic::OnKeyPressUp()
{
    cursorVisible = true;
    if (geometry) geometry->moveCursor(0, -1);
}

void MainWindowLogic::OnKeyPressDown()
{
    cursorVisible = true;
    if (geometry) geometry->moveCursor(0, 1);
}

void MainWindowLogic::OnKeyPressLeft()
{
    cursorVisible = true;
    if (geometry) geometry->moveCursor(-1, 0);
}

void MainWindowLogic::OnKeyPressRight()
{
    cursorVisible = true;
    if (geometry) geometry->moveCursor(1, 0);
}

void MainWindowLogic::OnKeyPressPlace()
{
    if (!geometry) return;
    // The first press only brings a hidden cursor back; it does not place a mark blindly.
    if (!cursorVisible) {
        cursorVisible = true;
        return;
    }
    handlePosition(geometry->cursor());
}



void MainWindowLogic::OnMouseMove(int positionX, int positionY)
{
    if (!geometry) return;
    geometry->onMouseMove(positionX, positionY);
}

void MainWindowLogic::OnMouseClick(int positionX, int positionY)
{
    if (!geometry) return;
    geometry->onMouseMove(positionX, positionY);
    const auto p = geometry->hovered();
    if (!p.has_value())
    {
        return;
    }
    cursorVisible = false;
    handlePosition(p.value());
}

void MainWindowLogic::handlePosition(Position p)
{
    handleResult(model->placeHuman(p));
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
