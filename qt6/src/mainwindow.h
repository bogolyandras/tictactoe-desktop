#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

class BoardWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT

    BoardWidget* m_board;

public:
    explicit MainWindow(QWidget* parent = nullptr);
};

#endif // MAINWINDOW_H
