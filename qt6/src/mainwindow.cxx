#include "mainwindow.h"

#include <QAction>
#include <QApplication>
#include <QDesktopServices>
#include <QDialog>
#include <QGridLayout>
#include <QLabel>
#include <QPushButton>
#include <QUrl>
#include <QKeySequence>
#include <QSizePolicy>
#include <QToolBar>
#include <QWidget>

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

    m_board->setFocus();
}
