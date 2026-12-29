#include "ModDetails.h"

#include <QDir>
#include <QFormLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace {
QLabel *addField(QFormLayout *form, const QString &title)
{
    auto *label = new QLabel;
    label->setTextFormat(Qt::PlainText);
    label->setTextInteractionFlags(Qt::TextSelectableByMouse);
    label->setWordWrap(true);
    form->addRow(title, label);
    return label;
}

QString orNotGiven(const QString &text)
{
    return text.isEmpty() ? QString("Not given") : text;
}

QString gameVersion(const QString &version)
{
    bool isNumber = false;
    const int number = version.toInt(&isNumber);
    return isNumber ? QString::number(number / 100.0, 'f', 2) : version;
}
}

ModDetails::ModDetails(QWidget *parent)
    : QWidget(parent)
{
    auto *form = new QFormLayout;
    name = addField(form, "Name:");
    author = addField(form, "Author:");
    version = addField(form, "Version:");
    date = addField(form, "Date:");
    id = addField(form, "ID:");
    folder = addField(form, "Folder:");
    problem = addField(form, "Problem:");

    description = new QPlainTextEdit;
    description->setReadOnly(true);

    dependencies = new QTreeWidget;
    dependencies->setHeaderLabels({"Needs", "Minimum version", "Required", "Installed"});
    dependencies->setRootIsDecorated(false);
    dependencies->setColumnWidth(0, 230);
    dependencies->setColumnWidth(1, 110);

    auto *layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(new QLabel("Description:"));
    layout->addWidget(description, 2);
    layout->addWidget(new QLabel("Dependencies:"));
    layout->addWidget(dependencies, 1);
    clear();
}

void ModDetails::showMod(const ModInfo &mod, const QSet<QString> &installedIds)
{
    name->setText(mod.name);
    author->setText(orNotGiven(mod.author));
    version->setText(orNotGiven(mod.version));
    date->setText(orNotGiven(mod.date));
    id->setText(orNotGiven(mod.id));
    folder->setText(QDir::toNativeSeparators(mod.folder));
    problem->setText(mod.problem.isEmpty() ? QString("None found") : mod.problem);
    description->setPlainText(orNotGiven(mod.description));

    dependencies->clear();
    for (const ModDependency &dependency : mod.dependencies) {
        const QString required = dependency.optional ? "Optional" : "Yes";
        if (dependency.id.isEmpty()) {
            new QTreeWidgetItem(dependencies, {"X4: Foundations", gameVersion(dependency.version), required, "-"});
            continue;
        }
        const QString title = dependency.name.isEmpty() ? dependency.id : dependency.name;
        const bool installed = installedIds.contains(dependency.id.toLower());
        auto *item = new QTreeWidgetItem(dependencies, {title, dependency.version, required, installed ? "Yes" : "No"});
        item->setToolTip(0, dependency.id);
    }
}

void ModDetails::clear()
{
    for (QLabel *label : {name, author, version, date, id, folder, problem})
        label->clear();
    description->clear();
    dependencies->clear();
}
