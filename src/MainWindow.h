#ifndef MODSTATION_MAINWINDOW_H
#define MODSTATION_MAINWINDOW_H

#include <QMainWindow>

class QLabel;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    QLabel *statusLabel;
};

#endif
