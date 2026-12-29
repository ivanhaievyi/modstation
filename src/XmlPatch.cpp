#include "XmlPatch.h"

bool isPatch(const XmlDocument &document)
{
    return document.root().name() == "diff";
}

PatchTarget findTarget(const XmlDocument &document, const XmlNode &operation)
{
    PatchTarget target;
    const QString silent = operation.attribute("silent");
    target.optional = silent == "true" || silent == "1";

    bool readable = false;
    const QString condition = operation.attribute("if");
    if (!condition.isEmpty()) {
        const bool met = !document.select("/*[" + condition + "]", &readable).isEmpty();
        if (!readable)
            target.problem = "Its condition could not be read: " + condition;
        else if (!met)
            target.problem = "Its condition is not met: " + condition;
        if (!target.problem.isEmpty())
            return target;
    }

    const QList<XmlNode> matches = document.select(operation.attribute("sel"), &readable);
    if (!readable)
        target.problem = "The place it points to could not be read";
    else if (matches.isEmpty())
        target.problem = "The place it points to is not in X4 or your DLCs";
    else if (matches.size() > 1)
        target.problem = QString("It points to %1 places, and X4 needs exactly one").arg(matches.size());
    else
        target.node = matches.first();
    return target;
}

QList<XmlNode> applyOperation(XmlNode target, const XmlNode &operation)
{
    QList<XmlNode> inserted;
    const QString action = operation.name();
    const QList<XmlNode> content = operation.childElements();

    if (action == "remove") {
        target.remove();
    } else if (action == "replace") {
        if (target.isElement() && !content.isEmpty())
            inserted << target.replaceWith(content.first());
        else
            target.setText(operation.text());
    } else if (action == "add") {
        const QString type = operation.attribute("type");
        const QString position = operation.attribute("pos");
        if (type.startsWith('@')) {
            target.setAttribute(type.mid(1), operation.text());
        } else if (position == "after" || position == "prepend") {
            for (auto it = content.crbegin(); it != content.crend(); ++it)
                inserted.prepend(position == "after" ? target.insertAfter(*it) : target.prepend(*it));
        } else {
            for (const XmlNode &child : content)
                inserted << (position == "before" ? target.insertBefore(child) : target.append(child));
        }
    }
    return inserted;
}

void applyPatch(XmlDocument &document, const XmlDocument &patch)
{
    for (const XmlNode &operation : patch.root().childElements()) {
        const PatchTarget target = findTarget(document, operation);
        if (target.problem.isEmpty())
            applyOperation(target.node, operation);
    }
}

void mergeCollection(XmlDocument &document, const XmlDocument &addition)
{
    XmlNode root = document.root();
    for (const XmlNode &child : addition.root().childElements())
        root.append(child);
}
