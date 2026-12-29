#ifndef MODSTATION_MAINWINDOW_H
#define MODSTATION_MAINWINDOW_H

#include "ModInfo.h"

#include <QMainWindow>

class ChangesView;
class ModDetails;
class QLabel;
class QTreeWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    void chooseGameFolder();
    void loadMods(const QString &gameFolder);
    void showSelectedMod();

    QLabel *gameFolderLabel;
    QTreeWidget *modList;
    QLabel *modCount;
    ModDetails *details;
    ChangesView *changes;
    QList<ModInfo> mods;
};

#endif
