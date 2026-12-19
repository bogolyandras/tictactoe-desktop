#include <QApplication>
#include <QIcon>
#include <QLibraryInfo>
#include <QLocale>
#include <QTranslator>

#include "mainwindow.h"

int main(int argc, char** argv)
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("tictactoe-qt");
    QApplication::setDesktopFileName("com.bogolyandras.tictactoe.qt");
    QApplication::setWindowIcon(QIcon::fromTheme("com.bogolyandras.tictactoe.qt", QIcon(":/icons/com.bogolyandras.tictactoe.qt.svg")));

    // Qt's own strings (standard buttons, ...), then ours; both are optional.
    QTranslator qtTranslator;
    if (qtTranslator.load(QLocale(), "qtbase", "_", QLibraryInfo::path(QLibraryInfo::TranslationsPath))) {
        QApplication::installTranslator(&qtTranslator);
    }
    QTranslator appTranslator;
    if (appTranslator.load(QLocale(), "tictactoe", "_", ":/i18n")) {
        QApplication::installTranslator(&appTranslator);
    }

    MainWindow window;
    window.show();
    return QApplication::exec();
}
