#include "mainwindow.h"

#include <QAction>
#include <QApplication>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QDialog>
#include <QGridLayout>
#include <QLabel>
#include <QPushButton>
#include <QUrl>
#include <QKeySequence>
#include <QSizePolicy>
#include <QStackedWidget>
#include <QToolBar>
#include <QWidget>

#include "boardwidget.h"
#include "startpage.h"

namespace {

QString modeTitle(const GameSetup& setup)
{
    const GameRules rules = setup.rules();
    return QCoreApplication::translate("MainWindow", "%1 in a row, %2 x %3").arg(winLengthOf(setup.mode)).arg(rules.width).arg(rules.height);
}

} // namespace

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent), m_stack(new QStackedWidget(this)), m_start(new StartPage(m_stack)),
      m_board(new BoardWidget(m_stack))
{
    setWindowTitle(tr("Tic-Tac-Toe"));
    resize(900, 700);
    m_stack->addWidget(m_start);
    m_stack->addWidget(m_board);
    setCentralWidget(m_stack);
    connect(m_start, &StartPage::startRequested, this, &MainWindow::startGame);

    auto* toolbar = addToolBar(tr("Game"));
    toolbar->setMovable(false);
    toolbar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);

    m_newGame = toolbar->addAction(QIcon::fromTheme("document-new"), tr("&New"));
    m_newGame->setShortcut(QKeySequence::New);
    connect(m_newGame, &QAction::triggered, this, &MainWindow::showStartPage);

    // An expanding spacer pushes the actions after it to the right edge of the toolbar.
    auto* spacer = new QWidget(toolbar);
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    toolbar->addWidget(spacer);

    auto* about = toolbar->addAction(QIcon::fromTheme("help-about"), tr("&About"));
    connect(about, &QAction::triggered, this, [this] {
        const QUrl website(QStringLiteral("https://www.bogolyandras.com/"));

        QDialog dialog(this);
        dialog.setWindowTitle(tr("About the author of TicTacToe"));

        auto* name = new QLabel(QStringLiteral("András Bögöly"), &dialog);
        auto* url = new QLabel(QStringLiteral("<a href=\"%1\">%1</a>").arg(website.toString()), &dialog);
        url->setTextFormat(Qt::RichText);
        url->setOpenExternalLinks(true);

        auto* close = new QPushButton(tr("Cl&ose"), &dialog);
        close->setDefault(true);
        connect(close, &QPushButton::clicked, &dialog, &QDialog::accept);
        auto* visit = new QPushButton(tr("Visit &website"), &dialog);
        connect(visit, &QPushButton::clicked, &dialog, [website] { QDesktopServices::openUrl(website); });

        // Each line of text shares a row with its button, as in the Win32 dialog. The dialog is not
        // resizable: its layout fixes the size to what the content needs.
        auto* layout = new QGridLayout(&dialog);
        layout->setHorizontalSpacing(24);
        layout->addWidget(name, 0, 0, Qt::AlignVCenter);
        layout->addWidget(close, 0, 1);
        layout->addWidget(url, 1, 0, Qt::AlignVCenter);
        layout->addWidget(visit, 1, 1);
        layout->setColumnStretch(0, 1);
        layout->setSizeConstraint(QLayout::SetFixedSize);
        dialog.exec();
    });

    // Unlike the other frontends, Qt skips the start screen on launch and opens the default game
    // (5 in a row, 35 x 25, human starts). "New" still leads to the start screen.
    startGame(GameSetup{});
}

void MainWindow::showStartPage()
{
    setWindowTitle(tr("Tic-Tac-Toe"));
    m_stack->setCurrentWidget(m_start);
    m_newGame->setEnabled(false);
    m_start->focusStart();
}

void MainWindow::startGame(const GameSetup& setup)
{
    setWindowTitle(tr("Tic-Tac-Toe") + QStringLiteral(" - ") + modeTitle(setup));
    m_stack->setCurrentWidget(m_board);
    m_newGame->setEnabled(true);
    m_board->setFocus();
    m_board->startGame(setup);
}
