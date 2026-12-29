#include "ModInfo.h"

#include <QDir>
#include <QFile>
#include <QXmlStreamReader>

#include <algorithm>

namespace {
ModInfo readMod(const QString &folder)
{
    ModInfo mod;
    mod.folder = folder;
    mod.name = QDir(folder).dirName();

    QFile file(folder + "/content.xml");
    if (!file.open(QIODevice::ReadOnly)) {
        mod.problem = "content.xml could not be opened: " + file.errorString();
        return mod;
    }

    QXmlStreamReader xml(&file);
    if (xml.readNextStartElement()) {
        if (xml.name() != QLatin1String("content"))
            xml.raiseError("it does not start with <content>");

        const auto content = xml.attributes();
        mod.id = content.value("id").toString();
        if (!content.value("name").isEmpty())
            mod.name = content.value("name").toString();
        mod.author = content.value("author").toString();
        mod.version = content.value("version").toString();
        mod.date = content.value("date").toString();
        mod.description = content.value("description").toString();
        if (content.hasAttribute("error"))
            mod.problem = "content.xml is marked with error " + content.value("error").toString();

        while (xml.readNextStartElement()) {
            if (xml.name() == QLatin1String("dependency")) {
                const auto attributes = xml.attributes();
                ModDependency dependency;
                dependency.id = attributes.value("id").toString();
                dependency.name = attributes.value("name").toString();
                dependency.version = attributes.value("version").toString();
                const QString optional = attributes.value("optional").toString();
                dependency.optional = optional == "true" || optional == "1";
                mod.dependencies << dependency;
            }
            xml.skipCurrentElement();
        }
    }
    if (xml.hasError())
        mod.problem = QString("content.xml could not be read fully (line %1): %2")
                          .arg(xml.lineNumber()).arg(xml.errorString());
    return mod;
}
}

QList<ModInfo> readInstalledMods(const QString &gameFolder)
{
    QList<ModInfo> mods;
    const QDir extensions(gameFolder + "/extensions");
    for (const QString &name : extensions.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        const QString folder = extensions.filePath(name);
        if (QFile::exists(folder + "/content.xml"))
            mods << readMod(folder);
    }
    std::sort(mods.begin(), mods.end(), [](const ModInfo &a, const ModInfo &b) {
        return a.name.compare(b.name, Qt::CaseInsensitive) < 0;
    });
    return mods;
}
