#include "GameFolder.h"

#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <QSettings>
#include <QStringList>

namespace {
const char settingsKey[] = "gameFolder";

QStringList steamLibraries()
{
    const QSettings steam("HKEY_CURRENT_USER\\Software\\Valve\\Steam", QSettings::NativeFormat);
    const QString steamFolder = steam.value("SteamPath").toString();
    if (steamFolder.isEmpty())
        return {};

    QStringList libraries{steamFolder};
    QFile file(steamFolder + "/steamapps/libraryfolders.vdf");
    if (file.open(QIODevice::ReadOnly)) {
        const QRegularExpression pathLine("\"path\"\\s+\"([^\"]+)\"");
        auto matches = pathLine.globalMatch(QString::fromUtf8(file.readAll()));
        while (matches.hasNext())
            libraries << matches.next().captured(1).replace("\\\\", "/");
    }
    return libraries;
}
}

QString GameFolder::find()
{
    const QString saved = QSettings().value(settingsKey).toString();
    if (isValid(saved))
        return saved;

    for (const QString &library : steamLibraries()) {
        const QString folder = library + "/steamapps/common/X4 Foundations";
        if (isValid(folder))
            return QDir(folder).canonicalPath();
    }
    return {};
}

bool GameFolder::isValid(const QString &folder)
{
    return !folder.isEmpty() && QFile::exists(folder + "/X4.exe");
}

void GameFolder::remember(const QString &folder)
{
    QSettings().setValue(settingsKey, folder);
}
