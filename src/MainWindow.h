#ifndef MODSTATION_MAINWINDOW_H
#define MODSTATION_MAINWINDOW_H

#include <QKeySequence>
#include <QMainWindow>

class QAction;
class QMenu;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    void createMenusAndToolBar();
    void createStatusBar();

    QAction *addPlaceholder(QMenu *menu, const QString &text,
                            const QKeySequence &shortcut = {});
};

#endif
