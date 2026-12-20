#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

class BoardWidget;
class QAction;
class QStackedWidget;
class StartPage;
struct GameSetup;

class MainWindow : public QMainWindow {
    Q_OBJECT

    QStackedWidget* m_stack;
    StartPage* m_start;
    BoardWidget* m_board;
    QAction* m_newGame;

    void showStartPage();
    void startGame(const GameSetup& setup);

public:
    explicit MainWindow(QWidget* parent = nullptr);
};

#endif // MAINWINDOW_H
