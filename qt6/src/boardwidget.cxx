#include "boardwidget.h"

#include <QKeyEvent>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>

#include "boardpainter.h"

namespace {

constexpr int FallbackCells = 15;   // size hint before the first game

} // namespace

BoardWidget::BoardWidget(QWidget* parent) : QWidget(parent)
{
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
    setAttribute(Qt::WA_OpaquePaintEvent);   // paintBoard() covers every pixel
}

QSize BoardWidget::sizeHint() const
{
    const Grid grid = m_model ? m_model->board().grid() : Grid(FallbackCells, FallbackCells);
    return { grid.width() * 25, grid.height() * 25 };
}

QSize BoardWidget::minimumSizeHint() const
{
    const Grid grid = m_model ? m_model->board().grid() : Grid(FallbackCells, FallbackCells);
    return { grid.width() * 10, grid.height() * 10 };
}

void BoardWidget::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    if (!m_model) {
        painter.fillRect(rect(), palette().window());
        return;
    }
    const BoardView view{ m_geometry->hovered(), m_geometry->cursor(), m_cursorVisible };
    paintBoard(painter, rect(), m_model->board(), *m_geometry, view, BoardTheme::forPalette(palette()),
        devicePixelRatioF());
}

void BoardWidget::resizeEvent(QResizeEvent* event)
{
    if (!m_geometry) {
        return;
    }
    m_geometry->changeSize(static_cast<float>(event->size().width()), static_cast<float>(event->size().height()));
}

void BoardWidget::mouseMoveEvent(QMouseEvent* event)
{
    if (!m_geometry) {
        return;
    }
    const auto before = m_geometry->hovered();
    const QPoint p = event->position().toPoint();
    m_geometry->onMouseMove(p.x(), p.y());
    if (m_geometry->hovered() != before) {   // repaint only when the hovered cell changes
        update();
    }
}

void BoardWidget::leaveEvent(QEvent*)
{
    if (!m_geometry) {
        return;
    }
    m_geometry->onMouseMove(-1, -1);
    update();
}

void BoardWidget::mousePressEvent(QMouseEvent* event)
{
    if (!m_geometry || event->button() != Qt::LeftButton) {
        return;
    }
    const QPoint p = event->position().toPoint();
    m_geometry->onMouseMove(p.x(), p.y());
    if (const auto cell = m_geometry->hovered()) {
        m_cursorVisible = false;
        place(*cell);
    }
}

void BoardWidget::keyPressEvent(QKeyEvent* event)
{
    if (!m_geometry) {
        QWidget::keyPressEvent(event);
        return;
    }
    switch (event->key()) {
    case Qt::Key_Up: m_cursorVisible = true; m_geometry->moveCursor(0, -1); break;
    case Qt::Key_Down: m_cursorVisible = true; m_geometry->moveCursor(0, 1); break;
    case Qt::Key_Left: m_cursorVisible = true; m_geometry->moveCursor(-1, 0); break;
    case Qt::Key_Right: m_cursorVisible = true; m_geometry->moveCursor(1, 0); break;
    case Qt::Key_Return:
    case Qt::Key_Enter:
    case Qt::Key_Space:
        // The first press only brings a hidden cursor back; it does not place a mark blindly.
        if (!m_cursorVisible) {
            m_cursorVisible = true;
        } else {
            place(m_geometry->cursor());
            return;
        }
        break;
    default: QWidget::keyPressEvent(event); return;
    }
    update();
}

void BoardWidget::place(const Position p) { handleResult(m_model->placeHuman(p)); }

void BoardWidget::startGame(const GameSetup& setup)
{
    m_model = std::make_unique<GameModel>(setup.rules());
    m_geometry = std::make_unique<GridGeometry>(m_model->board().grid());
    m_geometry->changeSize(static_cast<float>(width()), static_cast<float>(height()));
    m_cursorVisible = false;
    updateGeometry();
    update();
    handleResult(m_model->setHumanStarts(setup.humanStarts));
}

void BoardWidget::handleResult(const std::expected<TurnResult, GameError>& result)
{
    update();
    if (!result) {
        // A rejected click changed nothing: ignore it. An AI fault may have changed the board.
        if (!result.error().isRejectedHumanMove()) {
            QMessageBox::critical(this, tr("Internal error: start a new game"),
                QString::fromStdString(describe(result.error())));
        }
        return;
    }
    switch (result->outcome) {
    case GameOutcome::HumanWon: QMessageBox::information(this, tr("Game over"), tr("You won!")); break;
    case GameOutcome::HumanLost: QMessageBox::information(this, tr("Game over"), tr("You lost!")); break;
    case GameOutcome::Draw:
        QMessageBox::information(this, tr("Game over"), tr("The board is full: it's a draw."));
        break;
    case GameOutcome::None: break;
    }
}
