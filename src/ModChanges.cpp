#include "ModChanges.h"

#include "XmlPatch.h"

#include <QFileInfo>
#include <QHash>
#include <QMap>
#include <QRegularExpression>
#include <QSet>

const QString notAppliedKind = QStringLiteral("Not applied");

namespace {
const int longestCode = 200000;

QString withoutExtensionFolder(const QString &path)
{
    return path.startsWith("extensions/") ? path.section('/', 2) : path;
}

bool isScript(const QString &path)
{
    const QString inner = withoutExtensionFolder(path);
    return inner.startsWith("md/") || inner.startsWith("aiscripts/");
}

bool isReadable(const QString &path)
{
    static const QSet<QString> suffixes{"xml", "lua", "txt", "md", "csv", "ps1", "html", "css", "js", "json", "xsd"};
    return suffixes.contains(QFileInfo(path).suffix().toLower());
}

QString kindOf(const QString &path)
{
    static const QList<QPair<QString, QString>> kinds{
        {"libraries/wares.", "Wares"},
        {"libraries/jobs.", "Ship jobs"},
        {"libraries/", "Game libraries"},
        {"md/", "Missions and events"},
        {"aiscripts/", "Ship behaviour"},
        {"t/", "Text"},
        {"ui/", "Menus"},
        {"ui.xml", "Menus"},
        {"index/", "File index"},
        {"maps/", "Map"},
        {"assets/units/", "Ships"},
        {"assets/structures/", "Stations"},
        {"assets/props/weaponsystems/", "Weapons"},
        {"assets/fx/weaponfx/", "Weapons"},
        {"assets/props/engines/", "Engines"},
        {"assets/props/surfaceelements/", "Shields and ship parts"},
        {"assets/", "Other objects"},
    };
    const QString inner = withoutExtensionFolder(path);
    if (!isReadable(path) && !inner.startsWith("ui/"))
        return "Models, textures and sounds";
    for (const auto &kind : kinds) {
        if (inner.startsWith(kind.first))
            return kind.second;
    }
    return "Other files";
}

QString shortened(QString text, int length = 160)
{
    text = text.simplified();
    return text.size() > length ? text.left(length) + "..." : text;
}

QString code(const QString &text)
{
    return text.size() > longestCode ? text.left(longestCode) + "\n... (too long to show in full)" : text;
}

QString startTag(const XmlNode &element)
{
    QString text = "<" + element.name();
    for (const auto &attribute : element.attributes())
        text += QString(" %1=\"%2\"").arg(attribute.first, attribute.second);
    return shortened(text + ">");
}

QString keyOf(const XmlNode &element)
{
    for (const char *name : {"id", "name", "method", "ware", "ref", "macro", "race", "faction", "level"}) {
        const QString value = element.attribute(name);
        if (!value.isEmpty() && !value.contains('{'))
            return value;
    }
    return {};
}

QString stepTitle(const XmlNode &element)
{
    const QString key = keyOf(element);
    return key.isEmpty() ? element.name() : element.name() + " " + shortened(key, 60);
}

QString languageTitle(const QString &path)
{
    static const QHash<int, QString> languages{
        {7, "Russian"}, 
        {44, "English"},
        {380, "Ukrainian"},
        {33, "French"}, {34, "Spanish"}, {39, "Italian"}, {42, "Czech"},
        {48, "Polish"}, {49, "German"}, {55, "Portuguese"}, {81, "Japanese"},
        {82, "Korean"}, {86, "Chinese (simplified)"}, {88, "Chinese (traditional)"},
        {90, "Turkish"}, {359, "Bulgarian"},
    };
    static const QRegularExpression code("-l(\\d+)\\.xml$");
    const QRegularExpressionMatch match = code.match(path);
    const QString file = QFileInfo(path).fileName();
    if (!match.hasMatch())
        return "All languages (" + file + ")";
    const QString language = languages.value(match.captured(1).toInt());
    return language.isEmpty() ? file : language;
}

QList<XmlNode> pathTo(const XmlNode &element)
{
    QList<XmlNode> path;
    for (XmlNode node = element; node.isElement(); node = node.parent())
        path.prepend(node);
    return path;
}

class ChangeReader
{
public:
    ChangeReader(const GameData &game, const ModInfo &mod, const std::atomic_bool &cancelled)
        : game(game), mod(mod), files(FileSource::openExtension(mod.folder, game.version())), cancelled(cancelled)
    {
        for (const QString &path : {QString("t/0001-l044.xml"), QString("t/0001.xml")}) {
            const QByteArray data = files.read(path);
            if (!data.isEmpty())
                modTexts << readTexts(data);
        }
        for (const TextTable &table : modTexts)
            textTables << &table;
        textTables << &game.englishTexts();
    }

    QList<ModChange> read()
    {
        for (const QString &catalog : files.skippedCatalogs()) {
            ModChange change;
            change.kind = notAppliedKind;
            change.item = catalog;
            change.file = catalog;
            const QRegularExpressionMatch version = QRegularExpression("^\\w+_v(\\d+)\\.cat$").match(catalog);
            change.note = version.hasMatch()
                ? QString("X4 only loads this archive on version %1, and you have %2.")
                      .arg(version.captured(1).toInt() / 100.0, 0, 'f', 2).arg(game.version() / 100.0, 0, 'f', 2)
                : QString("Modstation can't read this kind of archive yet.");
            change.after = change.note;
            changes << change;
        }
        for (const QString &path : files.paths()) {
            if (cancelled)
                break;
            if (path != "content.xml")
                readFile(path);
        }
        return changes;
    }

private:
    QString fileTitle(const QString &path) const
    {
        if (path.startsWith("t/"))
            return languageTitle(path);
        return QFileInfo(path).fileName();
    }

    static QString readableText(const QString &value, const QList<const TextTable *> &tables)
    {
        const QString resolved = value.contains('{') ? resolveText(value, tables) : value;
        return resolved == value ? value : resolved + "  " + value;
    }

    QString oldText(const QString &value) const
    {
        return readableText(value, {&game.englishTexts()});
    }

    QString newText(const QString &value) const
    {
        return readableText(value, textTables);
    }

    ModChange newChange(const QString &path) const
    {
        ModChange change;
        change.kind = kindOf(path);
        change.file = path;
        change.item = fileTitle(path);
        return change;
    }

    void addNotApplied(const QString &path, const QString &what, const QString &reason, const QString &afterCode)
    {
        ModChange change = newChange(path);
        change.kind = notAppliedKind;
        change.item = path;
        change.what = what;
        change.after = reason;
        change.note = reason;
        change.afterCode = code(afterCode);
        changes << change;
    }

    void readFile(const QString &path)
    {
        const QString missing = game.missingExtension(path);
        if (!missing.isEmpty()) {
            addNotApplied(path, {}, QString("It is for \"%1\", which is not an installed DLC.").arg(missing), textOf(path));
            return;
        }
        if (!path.endsWith(".xml") || path == "ui.xml") {
            addWholeFile(path);
            return;
        }

        XmlDocument document;
        if (!document.load(files.read(path))) {
            addNotApplied(path, {}, "This file is not valid XML: " + document.error(), textOf(path));
            return;
        }
        if (isPatch(document))
            readPatch(path, document);
        else if (document.root().name() == "language")
            readLanguage(path, document);
        else if (game.contains(path) && !isScript(path))
            readCopy(path, document);
        else
            addWholeFile(path, &document);
    }

    QString textOf(const QString &path) const
    {
        if (!isReadable(path))
            return {};
        return QString::fromUtf8(files.read(path));
    }

    void addWholeFile(const QString &path, const XmlDocument *document = nullptr)
    {
        ModChange change = newChange(path);
        const bool replaces = path != "ui.xml" && game.contains(path);
        change.what = replaces ? "Replaces X4's file" : "New file";
        change.after = QString("%1 KB").arg(qMax<qint64>(1, files.size(path) / 1024));
        change.afterCode = code(textOf(path));
        if (replaces && isReadable(path))
            change.beforeCode = code(QString::fromUtf8(game.read(path)));
        if (!isReadable(path))
            change.note = "This file can't be shown as text.";
        if (document && !isScript(path)) {
            const QList<XmlNode> children = document->root().childElements();
            if (children.size() == 1)
                change.item = itemTitle(children.first(), path);
        }
        changes << change;
    }

    QString itemTitle(const XmlNode &item, const QString &path) const
    {
        QString id = item.attribute("id");
        QString name = item.attribute("name");
        if (id.isEmpty()) {
            id = name;
            const QList<XmlNode> identification = item.select("properties/identification/@name");
            name = identification.isEmpty() ? QString() : identification.first().text();
        }
        if (id.isEmpty())
            return fileTitle(path);
        const QString resolved = resolveText(name, textTables);
        const bool readable = !resolved.isEmpty() && !resolved.contains('{') && resolved != id;
        return readable ? QString("%1 (%2)").arg(resolved, id) : id;
    }

    void place(ModChange &change, const XmlNode &element) const
    {
        const QList<XmlNode> path = pathTo(element);
        if (isScript(change.file)) {
            QString section;
            for (const XmlNode &step : path.mid(1)) {
                const QString name = step.attribute("name");
                if (!name.isEmpty() && (step.name() == "cue" || step.name() == "library" || step.name() == "handler"))
                    section = step.name() + " " + name;
            }
            change.what = section;
            return;
        }

        qsizetype item = -1;
        for (qsizetype i = 1; i < path.size() && item < 0; ++i) {
            if (path[i].hasAttribute("id") || path[i].hasAttribute("name"))
                item = i;
        }
        if (item > 0)
            change.item = itemTitle(path[item], change.file);

        QStringList steps;
        for (qsizetype i = qMax<qsizetype>(item, 0) + 1; i < path.size(); ++i) {
            if (path[i].name() != "properties")
                steps << stepTitle(path[i]);
        }
        change.what = steps.join(", ");
    }

    static QString joined(const QString &first, const QString &second)
    {
        return first.isEmpty() ? second : first + ", " + second;
    }

    void readPatch(const QString &path, const XmlDocument &patch)
    {
        XmlDocument document;
        if (!game.contains(path) || !game.load(path, document)) {
            const QString reason = game.contains(path)
                ? "X4's own file could not be read: " + document.error()
                : QString("X4 and your DLCs have no such file. Another mod may add it.");
            addNotApplied(path, {}, reason, textOf(path));
            return;
        }

        const QString note = isPatch(document)
            ? "This changes the DLC's own patch, not the game file behind it." : "";
        for (const XmlNode &operation : patch.root().childElements()) {
            if (cancelled)
                return;
            const PatchTarget target = findTarget(document, operation);
            if (!target.problem.isEmpty()) {
                QString reason = target.problem + ".";
                if (target.optional)
                    reason += " The mod marks this change as optional.";
                addNotApplied(path, shortened(operation.name() + " " + operation.attribute("sel"), 300),
                              reason, operation.xml());
                continue;
            }
            const qsizetype first = changes.size();
            readOperation(path, target.node, operation);
            for (qsizetype i = first; i < changes.size(); ++i)
                changes[i].note = note;
        }
    }

    void readOperation(const QString &path, XmlNode target, const XmlNode &operation)
    {
        const QString action = operation.name();
        const QString type = operation.attribute("type");
        const bool addsAttribute = action == "add" && type.startsWith('@');

        if (addsAttribute || target.isAttribute()) {
            const XmlNode owner = target.isAttribute() ? target.parent() : target;
            const QString name = target.isAttribute() ? target.name() : type.mid(1);
            ModChange change = newChange(path);
            place(change, owner);
            change.what = joined(change.what, isScript(path) ? owner.name() + " " + name : name);
            change.beforeCode = code(owner.xml());
            change.before = owner.hasAttribute(name) ? oldText(owner.attribute(name)) : QString("(none)");
            applyOperation(target, operation);
            change.after = owner.hasAttribute(name) ? newText(owner.attribute(name)) : QString("(removed)");
            change.afterCode = code(owner.xml());
            addValueChange(change);
            return;
        }

        if (action == "add") {
            for (const XmlNode &added : applyOperation(target, operation))
                addElement(path, added);
            return;
        }

        const XmlNode replacement = operation.childElements().value(0);
        if (action == "replace" && target.isElement() && !replacement.isNull()) {
            const bool comparable = target.name() == replacement.name() && keyOf(target) == keyOf(replacement);
            if (comparable && !isScript(path)) {
                ModChange base = newChange(path);
                place(base, target);
                base.beforeCode = code(target.xml());
                base.afterCode = code(replacement.xml());
                const qsizetype first = changes.size();
                compare(base, target, replacement, hasItem(target));
                if (changes.size() == first)
                    addSame(base, target);
                applyOperation(target, operation);
                return;
            }
        }

        ModChange change = newChange(path);
        place(change, target.isElement() ? target : target.parent());
        if (isScript(path))
            change.what = joined(change.what, target.name());
        change.before = target.isElement() ? startTag(target) : shortened(target.text());
        change.beforeCode = code(target.xml());
        const QList<XmlNode> inserted = applyOperation(target, operation);
        if (action == "remove") {
            change.after = "(removed)";
        } else {
            const XmlNode result = inserted.isEmpty() ? target : inserted.first();
            change.after = result.isElement() ? startTag(result) : shortened(result.text());
            change.afterCode = code(result.xml());
        }
        if (change.after == change.before)
            change.after = change.beforeCode == change.afterCode ? "(same as X4)" : "Changed inside, see the code below";
        changes << change;
    }

    static bool hasItem(const XmlNode &element)
    {
        const QList<XmlNode> path = pathTo(element);
        for (qsizetype i = 1; i < path.size(); ++i) {
            if (path[i].hasAttribute("id") || path[i].hasAttribute("name"))
                return true;
        }
        return false;
    }

    void addSame(ModChange change, const XmlNode &element)
    {
        change.before = startTag(element);
        change.after = "(same as X4)";
        changes << change;
    }

    void addValueChange(ModChange change)
    {
        if (change.before == change.after)
            change.after += "  (same as X4)";
        changes << change;
    }

    void addElement(const QString &path, const XmlNode &added)
    {
        ModChange change = newChange(path);
        place(change, added);
        if (isScript(path))
            change.what = joined(change.what, added.name());
        change.what = change.what.isEmpty() ? "New " + added.name() : "New: " + change.what;
        change.before = "(none)";
        change.after = startTag(added);
        change.afterCode = code(added.xml());
        changes << change;
    }

    static QSet<QString> singleNames(const XmlNode &element)
    {
        QMap<QString, int> counts;
        for (const XmlNode &child : element.childElements())
            ++counts[child.name()];
        QSet<QString> result;
        for (auto it = counts.cbegin(); it != counts.cend(); ++it) {
            if (it.value() == 1)
                result << it.key();
        }
        return result;
    }

    static QMap<QString, XmlNode> childrenByKey(const XmlNode &element, QStringList &order,
                                                const QSet<QString> &single = {})
    {
        QMap<QString, XmlNode> result;
        QMap<QString, int> counts;
        for (const XmlNode &child : element.childElements()) {
            const QString key = child.name() + '\n' + (single.contains(child.name()) ? QString() : keyOf(child));
            const QString unique = key + '\n' + QString::number(counts[key]++);
            result.insert(unique, child);
            order << unique;
        }
        return result;
    }

    void compare(const ModChange &base, const XmlNode &before, const XmlNode &after, bool itemKnown = true)
    {
        ModChange change = base;
        QStringList names;
        for (const auto &attribute : before.attributes())
            names << attribute.first;
        for (const auto &attribute : after.attributes()) {
            if (!names.contains(attribute.first))
                names << attribute.first;
        }
        for (const QString &name : names) {
            if (before.hasAttribute(name) && after.hasAttribute(name) && before.attribute(name) == after.attribute(name))
                continue;
            change.what = joined(base.what, name);
            change.before = before.hasAttribute(name) ? oldText(before.attribute(name)) : QString("(none)");
            change.after = after.hasAttribute(name) ? newText(after.attribute(name)) : QString("(removed)");
            changes << change;
        }

        QStringList order;
        QStringList newOrder;
        const QSet<QString> single = singleNames(before) & singleNames(after);
        const QMap<QString, XmlNode> oldChildren = childrenByKey(before, order, single);
        const QMap<QString, XmlNode> newChildren = childrenByKey(after, newOrder, single);
        if (order.isEmpty() && newOrder.isEmpty() && before.text().trimmed() != after.text().trimmed()) {
            change.what = base.what;
            change.before = shortened(before.text());
            change.after = shortened(after.text());
            changes << change;
        }
        for (const QString &key : newOrder) {
            if (!order.contains(key))
                order << key;
        }
        for (const QString &key : order) {
            const XmlNode oldChild = oldChildren.value(key);
            const XmlNode newChild = newChildren.value(key);
            ModChange child = base;
            const XmlNode &shown = oldChild.isNull() ? newChild : oldChild;
            const bool isItem = !itemKnown && (shown.hasAttribute("id") || shown.hasAttribute("name"));
            if (isItem)
                child.item = itemTitle(shown, base.file);
            else if (shown.name() != "properties")
                child.what = joined(base.what, stepTitle(shown));
            if (!oldChild.isNull() && !newChild.isNull()) {
                compare(child, oldChild, newChild, itemKnown || isItem);
                continue;
            }
            if (oldChild.isNull())
                child.what = child.what.isEmpty() ? "New " + shown.name() : "New: " + child.what;
            child.before = oldChild.isNull() ? QString("(none)") : startTag(oldChild);
            child.after = newChild.isNull() ? QString("(removed)") : startTag(newChild);
            changes << child;
        }
    }

    void readCopy(const QString &path, const XmlDocument &document)
    {
        XmlDocument original;
        if (!game.load(path, original)) {
            addNotApplied(path, {}, "X4's own file could not be read: " + original.error(), textOf(path));
            return;
        }

        const QString inner = withoutExtensionFolder(path);
        const bool collection = inner.startsWith("libraries/") || inner.startsWith("index/") || inner.startsWith("maps/");
        const qsizetype first = changes.size();
        if (collection) {
            QStringList order;
            QStringList newOrder;
            const QMap<QString, XmlNode> oldChildren = childrenByKey(original.root(), order);
            const QMap<QString, XmlNode> newChildren = childrenByKey(document.root(), newOrder);
            for (const QString &key : newOrder) {
                const XmlNode added = newChildren.value(key);
                const XmlNode existing = oldChildren.value(key);
                if (existing.isNull() || keyOf(added).isEmpty()) {
                    addElement(path, added);
                    continue;
                }
                ModChange base = newChange(path);
                place(base, added);
                base.beforeCode = code(existing.xml());
                base.afterCode = code(added.xml());
                compare(base, existing, added);
            }
        } else {
            ModChange base = newChange(path);
            base.beforeCode = code(original.root().xml());
            base.afterCode = code(document.root().xml());
            compare(base, original.root(), document.root(), false);
        }
        for (qsizetype i = first; i < changes.size(); ++i)
            changes[i].note = "The mod ships its own copy of this X4 file.";
        if (changes.size() == first)
            addWholeFile(path, &document);
    }

    void readLanguage(const QString &path, const XmlDocument &document)
    {
        const TextTable &original = game.texts(path);
        const TextTable own = readTexts(files.read(path));
        for (const XmlNode &page : document.root().childElements()) {
            if (page.name() != "page")
                continue;
            const int pageId = page.attribute("id").toInt();
            int added = 0;
            for (const XmlNode &entry : page.childElements()) {
                const int id = entry.attribute("id").toInt();
                const auto found = original.constFind({pageId, id});
                if (found == original.constEnd()) {
                    ++added;
                    continue;
                }
                ModChange change = newChange(path);
                change.what = QString("Page %1, text %2").arg(pageId).arg(id);
                change.before = shortened(resolveText(*found, {&original}));
                change.after = shortened(resolveText(entry.text(), {&own, &original}));
                change.beforeCode = *found;
                change.afterCode = entry.xml();
                addValueChange(change);
            }
            if (added > 0) {
                ModChange change = newChange(path);
                change.what = QString("New texts on page %1").arg(pageId);
                change.before = "(none)";
                change.after = QString("%1 texts").arg(added);
                change.afterCode = code(page.xml());
                changes << change;
            }
        }
    }

    const GameData &game;
    const ModInfo &mod;
    const FileSource files;
    const std::atomic_bool &cancelled;
    QList<TextTable> modTexts;
    QList<const TextTable *> textTables;
    QList<ModChange> changes;
};
}

QList<ModChange> readModChanges(const GameData &game, const ModInfo &mod, const std::atomic_bool &cancelled)
{
    return ChangeReader(game, mod, cancelled).read();
}
