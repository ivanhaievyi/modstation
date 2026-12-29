#include "GameData.h"

#include "XmlPatch.h"

#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <QSet>
#include <QXmlStreamReader>

namespace {
const QString englishFile = QStringLiteral("t/0001-l044.xml");

bool isCollection(const QString &path)
{
    return path.startsWith("libraries/") || path.startsWith("index/") || path.startsWith("t/")
        || path.startsWith("maps/");
}

int readGameVersion(const QString &gameFolder)
{
    QFile file(gameFolder + "/version.dat");
    if (!file.open(QIODevice::ReadOnly))
        return 0;
    return file.readAll().trimmed().toInt();
}

QList<ModInfo> inLoadOrder(QList<ModInfo> extensions)
{
    QList<ModInfo> ordered;
    QSet<QString> waiting;
    for (const ModInfo &extension : extensions)
        waiting << extension.id;

    while (!extensions.isEmpty()) {
        qsizetype next = 0;
        for (qsizetype i = 0; i < extensions.size(); ++i) {
            bool ready = true;
            for (const ModDependency &dependency : extensions[i].dependencies)
                ready = ready && !waiting.contains(dependency.id);
            if (ready) {
                next = i;
                break;
            }
        }
        waiting.remove(extensions[next].id);
        ordered << extensions.takeAt(next);
    }
    return ordered;
}
}

static QString withoutComments(const QString &text)
{
    QString result;
    int depth = 0;
    for (qsizetype i = 0; i < text.size(); ++i) {
        const QChar letter = text[i];
        if (letter == '\\' && i + 1 < text.size()) {
            if (depth == 0)
                result += text.mid(i, 2);
            ++i;
        } else if (letter == '(') {
            ++depth;
        } else if (letter == ')' && depth > 0) {
            --depth;
        } else if (depth == 0) {
            result += letter;
        }
    }
    return result;
}

TextTable readTexts(const QByteArray &data)
{
    TextTable texts;
    QXmlStreamReader xml(data);
    int page = -1;
    while (!xml.atEnd()) {
        if (xml.readNext() != QXmlStreamReader::StartElement)
            continue;
        if (xml.name() == QLatin1String("page")) {
            page = xml.attributes().value("id").toInt();
        } else if (xml.name() == QLatin1String("t")) {
            const int id = xml.attributes().value("id").toInt();
            texts.insert({page, id}, xml.readElementText(QXmlStreamReader::IncludeChildElements));
        }
    }
    return texts;
}

QString resolveText(const QString &text, const QList<const TextTable *> &tables)
{
    static const QRegularExpression reference("\\{\\s*(\\d+)\\s*,\\s*(\\d+)\\s*\\}");

    QString result = text;
    for (int depth = 0; depth < 8; ++depth) {
        const QRegularExpressionMatch match = reference.match(result);
        if (!match.hasMatch())
            break;
        const TextKey key(match.captured(1).toInt(), match.captured(2).toInt());
        QString value;
        for (const TextTable *table : tables) {
            const auto found = table->constFind(key);
            if (found != table->constEnd()) {
                value = *found;
                break;
            }
        }
        if (value.isEmpty())
            return text;
        result.replace(match.capturedStart(), match.capturedLength(), withoutComments(value));
    }
    static const QRegularExpression colour("\\\\033(#[0-9a-fA-F]+#|[A-Za-z])");
    result = withoutComments(result).remove(colour);
    return result.replace("\\(", "(").replace("\\)", ")").replace("\\n", " ").trimmed();
}

GameData::GameData(const QString &gameFolder, const QList<ModInfo> &extensions)
    : gameVersion(readGameVersion(gameFolder))
    , game(FileSource::openGame(gameFolder))
{
    QList<ModInfo> official;
    for (const ModInfo &extension : extensions) {
        if (extension.isOfficialDlc())
            official << extension;
    }
    for (const ModInfo &dlc : inLoadOrder(official))
        dlcs.append({QDir(dlc.folder).dirName().toLower(), FileSource::openExtension(dlc.folder, gameVersion)});
}

const FileSource *GameData::sourceFor(const QString &path, QString &innerPath) const
{
    if (!path.startsWith("extensions/")) {
        innerPath = path;
        return &game;
    }
    const QString folder = path.section('/', 1, 1);
    innerPath = path.section('/', 2);
    for (const Dlc &dlc : dlcs) {
        if (dlc.folder == folder)
            return &dlc.files;
    }
    return nullptr;
}

QString GameData::missingExtension(const QString &path) const
{
    QString innerPath;
    return sourceFor(path, innerPath) ? QString() : path.section('/', 1, 1);
}

bool GameData::contains(const QString &path) const
{
    QString innerPath;
    const FileSource *source = sourceFor(path, innerPath);
    return source && source->contains(innerPath);
}

QByteArray GameData::read(const QString &path) const
{
    QString innerPath;
    const FileSource *source = sourceFor(path, innerPath);
    return source ? source->read(innerPath) : QByteArray();
}

bool GameData::load(const QString &path, XmlDocument &document) const
{
    if (!document.load(read(path), true))
        return false;
    if (path.startsWith("extensions/"))
        return true;

    for (const Dlc &dlc : dlcs) {
        if (!dlc.files.contains(path))
            continue;
        XmlDocument addition;
        if (!addition.load(dlc.files.read(path), true))
            continue;
        if (isPatch(addition))
            applyPatch(document, addition);
        else if (isCollection(path))
            mergeCollection(document, addition);
        else
            document = addition;
    }
    return true;
}

const TextTable &GameData::texts(const QString &path) const
{
    auto found = textCache.find(path);
    if (found == textCache.end()) {
        TextTable table = readTexts(game.read(path));
        for (const Dlc &dlc : dlcs) {
            const QByteArray data = dlc.files.read(path);
            if (!data.isEmpty())
                table.insert(readTexts(data));
        }
        found = textCache.insert(path, table);
    }
    return *found;
}

const TextTable &GameData::englishTexts() const
{
    return texts(englishFile);
}
