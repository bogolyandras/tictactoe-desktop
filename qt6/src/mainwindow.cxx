#include "mainwindow.h"

#include <QAction>
#include <QApplication>
#include <QKeySequence>
#include <QMessageBox>
#include <QToolBar>

#include "boardwidget.h"

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent), m_board(new BoardWidget(this))
{
    setWindowTitle(tr("Tic-Tac-Toe"));
    resize(900, 700);
    setCentralWidget(m_board);

    auto* toolbar = addToolBar(tr("Game"));
    toolbar->setMovable(false);
    toolbar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);

    auto* newGame = toolbar->addAction(QIcon::fromTheme("document-new"), tr("&New"));
    newGame->setShortcut(QKeySequence::New);
    connect(newGame, &QAction::triggered, m_board, &BoardWidget::newGame);

    auto* humanStarts = toolbar->addAction(tr("I &start"));
    humanStarts->setCheckable(true);
    humanStarts->setChecked(m_board->humanStarts());
    connect(humanStarts, &QAction::toggled, m_board, &BoardWidget::setHumanStarts);

    auto* about = toolbar->addAction(QIcon::fromTheme("help-about"), tr("&About"));
    connect(about, &QAction::triggered, this, [this] {
        QMessageBox::about(this, tr("About Tic-Tac-Toe"),
            tr("<p><b>Tic-Tac-Toe</b></p><p>Get five marks in a row against a computer opponent.</p>"
               "<p>Click a cell or use the arrow keys and Enter.</p>"));
    });

    m_board->setFocus();
}
