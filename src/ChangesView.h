#ifndef MODSTATION_CHANGESVIEW_H
#define MODSTATION_CHANGESVIEW_H

#include "ModChanges.h"

#include <QWidget>

#include <memory>

class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QThread;
class QTreeWidget;
class QTreeWidgetItem;

class ChangesView : public QWidget
{
    Q_OBJECT

public:
    explicit ChangesView(QWidget *parent = nullptr);
    ~ChangesView() override;

    void setGame(const QString &gameFolder, const QList<ModInfo> &extensions);
    void showMod(const ModInfo &mod);
    void clear();

signals:
    void changesCounted(const QString &modFolder, int count);

private:
    struct Job;

    void startNextJob();
    void startJob(const ModInfo &mod, bool display);
    void finishJob();
    void stopJob();
    void showChanges(const QList<ModChange> &newChanges);
    void showSelectedChange();
    void applyFilter();
    void clearResults();

    QLabel *summary;
    QLineEdit *filter;
    QTreeWidget *tree;
    QLabel *file;
    QPlainTextEdit *beforeCode;
    QPlainTextEdit *afterCode;

    QString gameFolder;
    QList<ModInfo> extensions;
    std::shared_ptr<GameData> game;
    ModInfo wanted;
    QList<ModInfo> uncounted;
    bool waiting = false;
    std::shared_ptr<Job> job;
    QThread *thread = nullptr;
    QList<ModChange> changes;
};

#endif
