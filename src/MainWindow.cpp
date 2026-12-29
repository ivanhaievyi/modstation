#include "MainWindow.h"

#include <QLabel>
#include <QMenuBar>
#include <QStatusBar>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , statusLabel(new QLabel("Ready", this))
{
    setWindowTitle("Modstation");
    resize(960, 600);

    statusLabel->setAlignment(Qt::AlignCenter);
    statusLabel->setMinimumHeight(120);
    statusLabel->setText("Modstation");
    setCentralWidget(statusLabel);

    menuBar()->addMenu("File");
    statusBar()->showMessage("Ready");
}
