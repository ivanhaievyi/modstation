#ifndef MODSTATION_MODDETAILS_H
#define MODSTATION_MODDETAILS_H

#include "ModInfo.h"

#include <QSet>
#include <QWidget>

class QLabel;
class QPlainTextEdit;
class QTreeWidget;

class ModDetails : public QWidget
{
public:
    explicit ModDetails(QWidget *parent = nullptr);

    void showMod(const ModInfo &mod, const QSet<QString> &installedIds);
    void clear();

private:
    QLabel *name;
    QLabel *author;
    QLabel *version;
    QLabel *date;
    QLabel *id;
    QLabel *folder;
    QLabel *problem;
    QPlainTextEdit *description;
    QTreeWidget *dependencies;
};

#endif
