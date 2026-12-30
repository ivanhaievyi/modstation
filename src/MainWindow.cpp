#include "MainWindow.h"

#include "ChangesView.h"
#include "GameFolder.h"
#include "ModDetails.h"

#include <QApplication>
#include <QDir>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QSplitter>
#include <QTabWidget>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace {
const char geometryKey[] = "window/geometry";
const char splitterKey[] = "window/splitter";
const char tabKey[] = "window/tab";
const char lastModKey[] = "window/lastMod";
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , gameFolderLabel(new QLabel)
    , modSearch(new QLineEdit)
    , modList(new QTreeWidget)
    , modCount(new QLabel)
    , details(new ModDetails)
    , changes(new ChangesView)
    , tabs(new QTabWidget)
    , splitter(new QSplitter)
{
    setWindowTitle(QApplication::applicationName());
    resize(1100, 700);

    auto *chooseButton = new QPushButton("Choose folder...");
    auto *folderRow = new QHBoxLayout;
    folderRow->addWidget(new QLabel("X4 folder:"));
    folderRow->addWidget(gameFolderLabel, 1);
    folderRow->addWidget(chooseButton);

    modSearch->setPlaceholderText("Search mods");
    modSearch->setClearButtonEnabled(true);

    modList->setHeaderLabels({"Mod", "Version", "Changes"});
    modList->setRootIsDecorated(false);
    modList->header()->setStretchLastSection(false);
    modList->header()->setSectionResizeMode(QHeaderView::ResizeToContents);
    modList->header()->setSectionResizeMode(0, QHeaderView::Stretch);

    auto *listSide = new QWidget;
    auto *listLayout = new QVBoxLayout(listSide);
    listLayout->addWidget(modSearch);
    listLayout->addWidget(modList, 1);
    listLayout->addWidget(modCount);

    tabs->addTab(details, "Details");
    tabs->addTab(changes, "Changes");

    splitter->addWidget(listSide);
    splitter->addWidget(tabs);
    splitter->setStretchFactor(1, 1);
    splitter->setSizes({380, 720});

    auto *central = new QWidget;
    auto *layout = new QVBoxLayout(central);
    layout->addLayout(folderRow);
    layout->addWidget(splitter, 1);
    setCentralWidget(central);

    connect(chooseButton, &QPushButton::clicked, this, &MainWindow::chooseGameFolder);
    connect(modList, &QTreeWidget::currentItemChanged, this, &MainWindow::showSelectedMod);
    connect(modSearch, &QLineEdit::textChanged, this, &MainWindow::filterMods);
    connect(changes, &ChangesView::changesCounted, this, &MainWindow::showChangeCount);

    restoreWindow();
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
        auto *item = new QTreeWidgetItem(modList, {mods[i].name, mods[i].version, "..."});
        item->setTextAlignment(2, Qt::AlignRight | Qt::AlignVCenter);
        item->setData(0, Qt::UserRole, i);
    }
    modCount->setText(QString("Mods: %1 (official DLCs not listed: %2)")
                          .arg(modList->topLevelItemCount()).arg(dlcCount));

    const QString lastMod = QSettings().value(lastModKey).toString();
    QTreeWidgetItem *selected = modList->topLevelItem(0);
    for (int i = 0; i < modList->topLevelItemCount(); ++i) {
        if (QDir(modOf(modList->topLevelItem(i)).folder).dirName() == lastMod)
            selected = modList->topLevelItem(i);
    }
    modList->setCurrentItem(selected);
    filterMods();
}

void MainWindow::showSelectedMod()
{
    const QTreeWidgetItem *item = modList->currentItem();
    if (!item)
        return;

    QSet<QString> installedIds;
    for (const ModInfo &mod : mods)
        installedIds << mod.id.toLower();
    const ModInfo &mod = modOf(item);
    details->showMod(mod, installedIds);
    changes->showMod(mod);
}

const ModInfo &MainWindow::modOf(const QTreeWidgetItem *item) const
{
    return mods[item->data(0, Qt::UserRole).toInt()];
}

void MainWindow::showChangeCount(const QString &modFolder, int count)
{
    for (int i = 0; i < modList->topLevelItemCount(); ++i) {
        QTreeWidgetItem *item = modList->topLevelItem(i);
        if (modOf(item).folder == modFolder)
            item->setText(2, QLocale().toString(count));
    }
}

void MainWindow::filterMods()
{
    const QString wanted = modSearch->text().trimmed();
    for (int i = 0; i < modList->topLevelItemCount(); ++i) {
        QTreeWidgetItem *item = modList->topLevelItem(i);
        const ModInfo &mod = modOf(item);
        const bool matches = mod.name.contains(wanted, Qt::CaseInsensitive)
            || mod.author.contains(wanted, Qt::CaseInsensitive);
        item->setHidden(!matches);
    }
}

void MainWindow::restoreWindow()
{
    const QSettings settings;
    restoreGeometry(settings.value(geometryKey).toByteArray());
    splitter->restoreState(settings.value(splitterKey).toByteArray());
    tabs->setCurrentIndex(settings.value(tabKey, 0).toInt());
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    QSettings settings;
    settings.setValue(geometryKey, saveGeometry());
    settings.setValue(splitterKey, splitter->saveState());
    settings.setValue(tabKey, tabs->currentIndex());
    if (const QTreeWidgetItem *item = modList->currentItem())
        settings.setValue(lastModKey, QDir(modOf(item).folder).dirName());
    QMainWindow::closeEvent(event);
}
