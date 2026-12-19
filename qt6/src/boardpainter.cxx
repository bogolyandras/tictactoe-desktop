#include "boardpainter.h"

#include <cmath>

#include <QPainter>
#include <QPen>

namespace {

constexpr qreal RingWidth = 2.0;
constexpr qreal MarkerInset = 0.12;   // of the cell, on each side
constexpr qreal MarkerStroke = 0.09;  // of the cell

QRectF toRect(const CellRect& c) { return { c.x, c.y, c.size, c.size }; }

// A ring drawn inside the cell, `offset` pixels from its edge.
void drawRing(QPainter& painter, const QColor& color, const QRectF& cell, qreal offset)
{
    painter.setPen(QPen(color, RingWidth, Qt::SolidLine, Qt::SquareCap, Qt::MiterJoin));
    painter.setBrush(Qt::NoBrush);
    const qreal inset = offset + RingWidth / 2.0;
    painter.drawRect(cell.adjusted(inset, inset, -inset, -inset));
}

} // namespace

BoardTheme BoardTheme::forPalette(const QPalette& palette)
{
    if (palette.color(QPalette::Window).lightness() < 128) {
        return { QColor::fromRgb(0x1E1F22), QColor::fromRgb(0x2B2D30), QColor::fromRgb(0x3C3F44), QColor::fromRgb(0x4ADE80), QColor::fromRgb(0xFB923C), QColor::fromRgb(0x4A3B12), QColor::fromRgb(0xF59E0B), QColor::fromRgb(0x3F9F73), QColor::fromRgb(0x2F3B35) };
    }
    return { QColor::fromRgb(0xF4F6F9), QColor::fromRgb(0xFFFFFF), QColor::fromRgb(0xD9DFE7), QColor::fromRgb(0x15803D), QColor::fromRgb(0xEA580C), QColor::fromRgb(0xFEF3C7), QColor::fromRgb(0xF59E0B), QColor::fromRgb(0x5FBF8F), QColor::fromRgb(0xEEF9F3) };
}

void paintBoard(QPainter& painter, const QRectF& area, const Board& board, const GridGeometry& geometry,
    const BoardView& view, const BoardTheme& theme, const qreal devicePixelRatio)
{
    const Grid& grid = board.grid();
    const std::optional<Move> lastMove = board.lastMove();

    // 1. Background
    painter.fillRect(area, theme.background);

    // 2. Cell fills and highlights
    for (size_t i = 0; i < grid.cellCount(); i++) {
        const Position position = grid.position(i);
        QColor fill = theme.cellFill;
        if (board.isWinningCell(i)) {
            fill = theme.winFill;
        } else if (view.hovered == position || (view.cursorVisible && view.cursor == position)) {
            fill = theme.hoverFill;
        }
        painter.fillRect(toRect(geometry.cellRect(position)), fill);
    }

    // 3. Grid lines, snapped to whole device pixels so that thin lines stay crisp
    {
        const auto snap = [devicePixelRatio](qreal v) { return std::floor(v * devicePixelRatio) / devicePixelRatio; };
        const qreal lineWidth = 1.0 / devicePixelRatio;
        const CellRect first = geometry.cellRect({ 0, 0 });
        const qreal left = snap(first.x);
        const qreal top = snap(first.y);
        const qreal right = snap(first.x + first.size * grid.width());
        const qreal bottom = snap(first.y + first.size * grid.height());
        for (int column = 0; column <= grid.width(); column++) {
            const qreal x = snap(first.x + first.size * column);
            painter.fillRect(QRectF(x, top, lineWidth, bottom - top + lineWidth), theme.gridLine);
        }
        for (int row = 0; row <= grid.height(); row++) {
            const qreal y = snap(first.y + first.size * row);
            painter.fillRect(QRectF(left, y, right - left + lineWidth, lineWidth), theme.gridLine);
        }
    }

    // 4. Marks
    painter.setRenderHint(QPainter::Antialiasing, true);
    for (size_t i = 0; i < grid.cellCount(); i++) {
        const Cell mark = board.cellAt(i);
        if (mark != Cell::Naught && mark != Cell::Cross) {
            continue;
        }
        const QRectF cell = toRect(geometry.cellRect(grid.position(i)));
        const qreal strokeWidth = cell.width() * MarkerStroke;
        const qreal inset = cell.width() * MarkerInset;
        painter.setBrush(Qt::NoBrush);
        if (mark == Cell::Naught) {
            painter.setPen(QPen(theme.naught, strokeWidth));
            const qreal half = strokeWidth / 2.0;
            painter.drawEllipse(cell.adjusted(inset + half, inset + half, -inset - half, -inset - half));
        } else {
            painter.setPen(QPen(theme.cross, strokeWidth, Qt::SolidLine, Qt::RoundCap));
            const QRectF r = cell.adjusted(inset, inset, -inset, -inset);
            painter.drawLine(r.topLeft(), r.bottomRight());
            painter.drawLine(r.bottomLeft(), r.topRight());
        }
    }
    painter.setRenderHint(QPainter::Antialiasing, false);

    // 5. Rings: last move, then hover and keyboard cursor on top. On the same cell the
    // last-move ring moves one ring width inward so that both stay visible.
    if (lastMove) {
        const Position p = lastMove->position;
        const bool covered = view.hovered == p || (view.cursorVisible && view.cursor == p);
        drawRing(painter, theme.lastMove, toRect(geometry.cellRect(p)), covered ? RingWidth : 0.0);
    }
    if (view.hovered) {
        drawRing(painter, theme.hoverRing, toRect(geometry.cellRect(*view.hovered)), 0.0);
    }
    if (view.cursorVisible) {
        drawRing(painter, theme.hoverRing, toRect(geometry.cellRect(view.cursor)), 0.0);
    }
}
