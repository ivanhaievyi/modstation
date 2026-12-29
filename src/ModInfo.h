#ifndef MODSTATION_MODINFO_H
#define MODSTATION_MODINFO_H

#include <QList>
#include <QString>

struct ModDependency
{
    QString id;
    QString name;
    QString version;
    bool optional = false;
};

struct ModInfo
{
    QString folder;
    QString id;
    QString name;
    QString author;
    QString version;
    QString date;
    QString description;
    QString problem;
    QList<ModDependency> dependencies;

    bool isOfficialDlc() const { return id.startsWith("ego_dlc_"); }
};

QList<ModInfo> readInstalledMods(const QString &gameFolder);

#endif
