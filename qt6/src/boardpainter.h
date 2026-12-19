#ifndef BOARDPAINTER_H
#define BOARDPAINTER_H

#include <optional>

#include <QColor>
#include <QPalette>
#include <QRectF>

#include "board.h"
#include "gridgeometry.h"

class QPainter;

struct BoardTheme {
    QColor background, cellFill, gridLine, cross, naught, winFill, lastMove, hoverRing, hoverFill;

    // Light or dark, depending on the window color of the palette.
    static BoardTheme forPalette(const QPalette& palette);
};

// Presentation state that is not part of the game.
struct BoardView {
    std::optional<Position> hovered;
    Position cursor;
    bool cursorVisible = false;
};

// The whole drawing, kept apart from the widget: it only needs a QPainter. A GPU renderer
// can later replace it behind the same inputs. `devicePixelRatio` is used to snap the grid lines.
void paintBoard(QPainter& painter, const QRectF& area, const Board& board, const GridGeometry& geometry,
    const BoardView& view, const BoardTheme& theme, qreal devicePixelRatio);

#endif // BOARDPAINTER_H
