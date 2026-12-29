#ifndef MODSTATION_GAMEDATA_H
#define MODSTATION_GAMEDATA_H

#include "FileSource.h"
#include "ModInfo.h"
#include "XmlDocument.h"

#include <QHash>
#include <QPair>

using TextKey = QPair<int, int>;
using TextTable = QHash<TextKey, QString>;

TextTable readTexts(const QByteArray &data);
QString resolveText(const QString &text, const QList<const TextTable *> &tables);

class GameData
{
public:
    GameData(const QString &gameFolder, const QList<ModInfo> &extensions);

    int version() const { return gameVersion; }
    bool contains(const QString &path) const;
    QByteArray read(const QString &path) const;
    bool load(const QString &path, XmlDocument &document) const;
    QString missingExtension(const QString &path) const;
    const TextTable &texts(const QString &path) const;
    const TextTable &englishTexts() const;

private:
    struct Dlc
    {
        QString folder;
        FileSource files;
    };

    const FileSource *sourceFor(const QString &path, QString &innerPath) const;

    int gameVersion = 0;
    FileSource game;
    QList<Dlc> dlcs;
    mutable QHash<QString, TextTable> textCache;
};

#endif
