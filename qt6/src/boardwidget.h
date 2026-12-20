#ifndef BOARDWIDGET_H
#define BOARDWIDGET_H

#include <expected>
#include <memory>

#include <QWidget>

#include "gamemodel.h"
#include "gamesetup.h"
#include "gridgeometry.h"

// Owns the GameModel and the GridGeometry; draws with paintBoard() and handles input.
class BoardWidget : public QWidget {
    Q_OBJECT

    std::unique_ptr<GameModel> m_model;        // null until startGame()
    std::unique_ptr<GridGeometry> m_geometry;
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

public slots:
    // Replaces the game with a new one; the AI opens if the human does not start.
    void startGame(const GameSetup& setup);
};

#endif // BOARDWIDGET_H
