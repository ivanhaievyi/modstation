#ifndef MODSTATION_FILESOURCE_H
#define MODSTATION_FILESOURCE_H

#include <QByteArray>
#include <QHash>
#include <QString>
#include <QStringList>

class FileSource
{
public:
    static FileSource openGame(const QString &folder);
    static FileSource openExtension(const QString &folder, int gameVersion);

    bool contains(const QString &path) const;
    bool replacesGameFile(const QString &path) const;
    qint64 size(const QString &path) const;
    QByteArray read(const QString &path) const;
    QStringList paths() const;
    QStringList skippedCatalogs() const { return skipped; }

private:
    struct Entry
    {
        int archive = -1;
        qint64 offset = 0;
        qint64 size = 0;
        bool replaces = false;
    };

    void addLooseFiles(const QString &folder, const QStringList &subfolders);
    void addCatalog(const QString &catalog, bool replaces);
    void addNumberedCatalogs(const QString &folder, const QString &prefix, bool replaces);

    QString root;
    QStringList archives;
    QStringList skipped;
    QHash<QByteArray, Entry> entries;
};

#endif
