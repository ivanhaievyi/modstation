#ifndef MODSTATION_MAINWINDOW_H
#define MODSTATION_MAINWINDOW_H

#include "ModInfo.h"

#include <QMainWindow>

class ChangesView;
class ModDetails;
class QLabel;
class QLineEdit;
class QSplitter;
class QTabWidget;
class QTreeWidget;
class QTreeWidgetItem;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void chooseGameFolder();
    void loadMods(const QString &gameFolder);
    void showSelectedMod();
    void showChangeCount(const QString &modFolder, int count);
    void filterMods();
    void restoreWindow();
    const ModInfo &modOf(const QTreeWidgetItem *item) const;

    QLabel *gameFolderLabel;
    QLineEdit *modSearch;
    QTreeWidget *modList;
    QLabel *modCount;
    ModDetails *details;
    ChangesView *changes;
    QTabWidget *tabs;
    QSplitter *splitter;
    QList<ModInfo> mods;
};

#endif
