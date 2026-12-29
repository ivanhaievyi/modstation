#include "FileSource.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QRegularExpression>

namespace {
QByteArray keyFor(const QString &path)
{
    return QString(path).replace('\\', '/').toLower().toUtf8();
}
}

FileSource FileSource::openGame(const QString &folder)
{
    FileSource source;
    source.root = folder;
    source.addLooseFiles(folder, {"aiscripts", "index", "libraries", "maps", "md", "t", "ui"});
    source.addNumberedCatalogs(folder, "", true);
    return source;
}

FileSource FileSource::openExtension(const QString &folder, int gameVersion)
{
    FileSource source;
    source.root = folder;
    source.addLooseFiles(folder, {});

    for (const QString &prefix : {QString("subst_"), QString("ext_")}) {
        const bool replaces = prefix == "subst_";
        source.addNumberedCatalogs(folder, prefix, replaces);
        const QString versioned = QString("%1/%2v%3.cat").arg(folder, prefix).arg(gameVersion);
        if (QFile::exists(versioned))
            source.addCatalog(versioned, replaces);
    }

    const QRegularExpression loaded(QString("^(ext|subst)_(\\d\\d|v%1)(_sig)?\\.cat$").arg(gameVersion));
    for (const QString &name : QDir(folder).entryList({"*.cat"}, QDir::Files)) {
        if (!loaded.match(name).hasMatch())
            source.skipped << name;
    }
    return source;
}

void FileSource::addLooseFiles(const QString &folder, const QStringList &subfolders)
{
    QStringList starts;
    for (const QString &subfolder : subfolders)
        starts << folder + "/" + subfolder;
    if (subfolders.isEmpty())
        starts << folder;

    const QDir rootFolder(folder);
    for (const QString &start : starts) {
        QDirIterator files(start, QDir::Files, QDirIterator::Subdirectories);
        while (files.hasNext()) {
            const QString path = files.next();
            const QString suffix = files.fileInfo().suffix().toLower();
            if (suffix == "cat" || suffix == "dat" || suffix == "sig")
                continue;
            Entry entry;
            entry.size = files.fileInfo().size();
            entries.insert(rootFolder.relativeFilePath(path).toLower().toUtf8(), entry);
        }
    }
}

void FileSource::addNumberedCatalogs(const QString &folder, const QString &prefix, bool replaces)
{
    for (int number = 1; number < 100; ++number) {
        const QString catalog = QString("%1/%2%3.cat").arg(folder, prefix).arg(number, 2, 10, QChar('0'));
        if (!QFile::exists(catalog))
            break;
        addCatalog(catalog, replaces);
    }
}

void FileSource::addCatalog(const QString &catalog, bool replaces)
{
    QFile file(catalog);
    if (!file.open(QIODevice::ReadOnly))
        return;

    archives << catalog.chopped(4) + ".dat";
    const QByteArray text = file.readAll();
    qint64 offset = 0;
    qsizetype start = 0;
    while (start < text.size()) {
        qsizetype end = text.indexOf('\n', start);
        if (end < 0)
            end = text.size();
        const QByteArray line = text.mid(start, end - start).trimmed();
        start = end + 1;

        const qsizetype checksum = line.lastIndexOf(' ');
        const qsizetype date = checksum > 0 ? line.lastIndexOf(' ', checksum - 1) : -1;
        const qsizetype sizeStart = date > 0 ? line.lastIndexOf(' ', date - 1) : -1;
        if (sizeStart <= 0)
            continue;

        Entry entry;
        entry.archive = int(archives.size()) - 1;
        entry.offset = offset;
        entry.size = line.mid(sizeStart + 1, date - sizeStart - 1).toLongLong();
        entry.replaces = replaces;
        offset += entry.size;

        const QByteArray name = line.left(sizeStart).toLower();
        if (!name.endsWith(".sig"))
            entries.insert(name, entry);
    }
}

bool FileSource::contains(const QString &path) const
{
    return entries.contains(keyFor(path));
}

bool FileSource::replacesGameFile(const QString &path) const
{
    return entries.value(keyFor(path)).replaces;
}

qint64 FileSource::size(const QString &path) const
{
    return entries.value(keyFor(path)).size;
}

QByteArray FileSource::read(const QString &path) const
{
    const auto found = entries.constFind(keyFor(path));
    if (found == entries.constEnd())
        return {};

    QFile file(found->archive < 0 ? root + "/" + path : archives[found->archive]);
    if (!file.open(QIODevice::ReadOnly) || !file.seek(found->offset))
        return {};
    return file.read(found->size);
}

QStringList FileSource::paths() const
{
    QStringList result;
    result.reserve(entries.size());
    for (auto it = entries.keyBegin(); it != entries.keyEnd(); ++it)
        result << QString::fromUtf8(*it);
    result.sort();
    return result;
}
