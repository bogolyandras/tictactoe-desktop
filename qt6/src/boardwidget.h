#ifndef BOARDWIDGET_H
#define BOARDWIDGET_H

#include <expected>

#include <QWidget>

#include "gamemodel.h"
#include "gridgeometry.h"

// Owns the GameModel and the GridGeometry; draws with paintBoard() and handles input.
class BoardWidget : public QWidget {
    Q_OBJECT

    GameModel m_model;
    GridGeometry m_geometry;
    bool m_cursorVisible = false;

    void handleResult(const std::expected<TurnResult, GameError>& result);
    void place(Position p);

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

public:
    explicit BoardWidget(QWidget* parent = nullptr);

    [[nodiscard]] QSize sizeHint() const override;
    [[nodiscard]] QSize minimumSizeHint() const override;
    [[nodiscard]] bool humanStarts() const { return m_model.humanStarts(); }

public slots:
    void newGame();
    // Starts a new game if the table is untouched, letting the AI open.
    void setHumanStarts(bool humanStarts);
};

#endif // BOARDWIDGET_H
