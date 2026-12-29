#include "MainWindow.h"

#include "ChangesView.h"
#include "GameFolder.h"
#include "ModDetails.h"

#include <QApplication>
#include <QDir>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSplitter>
#include <QTabWidget>
#include <QTreeWidget>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , gameFolderLabel(new QLabel)
    , modList(new QTreeWidget)
    , modCount(new QLabel)
    , details(new ModDetails)
    , changes(new ChangesView)
{
    setWindowTitle(QApplication::applicationName());
    resize(1100, 700);

    auto *chooseButton = new QPushButton("Choose folder...");
    auto *folderRow = new QHBoxLayout;
    folderRow->addWidget(new QLabel("X4 folder:"));
    folderRow->addWidget(gameFolderLabel, 1);
    folderRow->addWidget(chooseButton);

    modList->setHeaderLabels({"Mod", "Version"});
    modList->setRootIsDecorated(false);
    modList->setColumnWidth(0, 230);

    auto *listSide = new QWidget;
    auto *listLayout = new QVBoxLayout(listSide);
    listLayout->addWidget(modList, 1);
    listLayout->addWidget(modCount);

    auto *tabs = new QTabWidget;
    tabs->addTab(details, "Details");
    tabs->addTab(changes, "Changes");

    auto *splitter = new QSplitter;
    splitter->addWidget(listSide);
    splitter->addWidget(tabs);
    splitter->setStretchFactor(1, 1);
    splitter->setSizes({330, 770});

    auto *central = new QWidget;
    auto *layout = new QVBoxLayout(central);
    layout->addLayout(folderRow);
    layout->addWidget(splitter, 1);
    setCentralWidget(central);

    connect(chooseButton, &QPushButton::clicked, this, &MainWindow::chooseGameFolder);
    connect(modList, &QTreeWidget::currentItemChanged, this, &MainWindow::showSelectedMod);

    loadMods(GameFolder::find());
}

void MainWindow::chooseGameFolder()
{
    const QString folder = QFileDialog::getExistingDirectory(this, "Choose the X4: Foundations folder");
    if (folder.isEmpty())
        return;
    if (!GameFolder::isValid(folder)) {
        QMessageBox::warning(this, "X4 not found", "That folder does not contain X4.exe.");
        return;
    }
    GameFolder::remember(folder);
    loadMods(folder);
}

void MainWindow::loadMods(const QString &gameFolder)
{
    modList->clear();
    details->clear();
    mods.clear();
    changes->setGame(gameFolder, {});

    if (gameFolder.isEmpty()) {
        gameFolderLabel->setText("Not found. Choose the folder that contains X4.exe.");
        modCount->clear();
        return;
    }

    gameFolderLabel->setText(QDir::toNativeSeparators(gameFolder));
    mods = readInstalledMods(gameFolder);
    changes->setGame(gameFolder, mods);

    int dlcCount = 0;
    for (int i = 0; i < mods.size(); ++i) {
        if (mods[i].isOfficialDlc()) {
            ++dlcCount;
            continue;
        }
        auto *item = new QTreeWidgetItem(modList, {mods[i].name, mods[i].version});
        item->setData(0, Qt::UserRole, i);
    }
    modCount->setText(QString("Mods: %1 (official DLCs not listed: %2)")
                          .arg(modList->topLevelItemCount()).arg(dlcCount));
    modList->setCurrentItem(modList->topLevelItem(0));
}

void MainWindow::showSelectedMod()
{
    const QTreeWidgetItem *item = modList->currentItem();
    if (!item)
        return;

    QSet<QString> installedIds;
    for (const ModInfo &mod : mods)
        installedIds << mod.id.toLower();
    const ModInfo &mod = mods[item->data(0, Qt::UserRole).toInt()];
    details->showMod(mod, installedIds);
    changes->showMod(mod);
}
