#include "MainWindow.h"

#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QStatusBar>
#include <QToolBar>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(QApplication::applicationName());
    resize(1280, 800);

    createMenusAndToolBar();
    createStatusBar();
}

void MainWindow::createMenusAndToolBar()
{
    auto *toolBar = addToolBar("Main toolbar");
    toolBar->setObjectName("MainToolBar");

    QMenu *file = menuBar()->addMenu("&File");
    QAction *newMod = addPlaceholder(file, "&New mod...", QKeySequence::New);
    QAction *openMod = addPlaceholder(file, "&Open mod...", QKeySequence::Open);
    addPlaceholder(file, "New &file in mod...");
    addPlaceholder(file, "&Close mod");
    file->addSeparator();
    QAction *save = addPlaceholder(file, "&Save", QKeySequence::Save);
    QAction *saveAll = addPlaceholder(file, "Save a&ll", QKeySequence("Ctrl+Shift+S"));
    file->addSeparator();
    file->addAction("E&xit", this, &QWidget::close);

    QMenu *edit = menuBar()->addMenu("&Edit");
    QAction *undo = addPlaceholder(edit, "&Undo");
    QAction *redo = addPlaceholder(edit, "&Redo");
    edit->addSeparator();
    addPlaceholder(edit, "Cu&t");
    addPlaceholder(edit, "&Copy");
    addPlaceholder(edit, "&Paste");
    addPlaceholder(edit, "&Delete");
    edit->addSeparator();
    addPlaceholder(edit, "&Find...");
    addPlaceholder(edit, "Find in all &mods...");

    QMenu *view = menuBar()->addMenu("&View");
    view->addAction(toolBar->toggleViewAction());

    QMenu *mod = menuBar()->addMenu("&Mod");
    QAction *check = addPlaceholder(mod, "&Check for problems");
    QAction *install = addPlaceholder(mod, "&Install to game");
    addPlaceholder(mod, "&Remove from game");
    mod->addSeparator();
    addPlaceholder(mod, "&Package for release...");
    addPlaceholder(mod, "Open mod &folder");

    QMenu *git = menuBar()->addMenu("&Git");
    addPlaceholder(git, "C&lone...");
    addPlaceholder(git, "Create &repository");
    git->addSeparator();
    addPlaceholder(git, "&Commit...");
    addPlaceholder(git, "&Pull");
    addPlaceholder(git, "Pu&sh");
    git->addSeparator();
    addPlaceholder(git, "New &branch...");
    addPlaceholder(git, "S&witch branch...");

    QMenu *game = menuBar()->addMenu("Ga&me");
    QAction *launch = addPlaceholder(game, "&Start X4");
    addPlaceholder(game, "&Installed mods...");
    addPlaceholder(game, "Save &games...");
    game->addSeparator();
    addPlaceholder(game, "Open game &folder");

    QMenu *help = menuBar()->addMenu("&Help");
    addPlaceholder(help, "&Documentation");
    addPlaceholder(help, "&About");

    toolBar->addActions({newMod, openMod, save, saveAll});
    toolBar->addSeparator();
    toolBar->addActions({undo, redo});
    toolBar->addSeparator();
    // The mod that Check, Install and the Git menu act on.
    toolBar->addWidget(new QLabel(" Active mod: "));
    auto *activeMod = new QComboBox;
    activeMod->addItems({"Example mod 1", "Example mod 2"});
    toolBar->addWidget(activeMod);
    toolBar->addActions({check, install, launch});
}

void MainWindow::createStatusBar()
{
    statusBar()->showMessage("Ready");
    statusBar()->addPermanentWidget(new QLabel("Branch: -"));
    statusBar()->addPermanentWidget(new QLabel("X4 folder: not set"));
    statusBar()->addPermanentWidget(new QLabel("Game: not checked"));
}

// Adds a menu item for a feature that does not exist yet.
QAction *MainWindow::addPlaceholder(QMenu *menu, const QString &text, const QKeySequence &shortcut)
{
    QAction *action = menu->addAction(text);
    action->setShortcut(shortcut);
    connect(action, &QAction::triggered, this, [this, action] {
        statusBar()->showMessage(action->toolTip() + ": not available yet", 4000);
    });
    return action;
}
