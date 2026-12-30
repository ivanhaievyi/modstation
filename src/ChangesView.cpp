#include "ChangesView.h"

#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMap>
#include <QPlainTextEdit>
#include <QSet>
#include <QSplitter>
#include <QTextBlock>
#include <QThread>
#include <QTreeWidget>
#include <QVBoxLayout>

#include <algorithm>

struct ChangesView::Job
{
    std::atomic_bool cancelled{false};
    bool outdated = false;
    bool display = false;
    ModInfo mod;
    std::shared_ptr<GameData> game;
    QList<ModChange> changes;
};

namespace {
QPlainTextEdit *createCodeBox(const QString &placeholder)
{
    auto *box = new QPlainTextEdit;
    box->setReadOnly(true);
    box->setLineWrapMode(QPlainTextEdit::NoWrap);
    box->setPlaceholderText(placeholder);
    return box;
}

void markLines(QPlainTextEdit *box, const QString &other, const QString &value, const QColor &colour)
{
    QSet<QString> otherLines;
    for (const QString &line : other.split('\n'))
        otherLines << line.trimmed();

    QList<QTextEdit::ExtraSelection> marks;
    QTextCursor target;
    bool foundValue = false;
    for (QTextBlock block = box->document()->begin(); block.isValid(); block = block.next()) {
        const QString line = block.text().trimmed();
        if (line.isEmpty() || otherLines.contains(line))
            continue;
        QTextEdit::ExtraSelection mark;
        mark.cursor = QTextCursor(block);
        mark.format.setBackground(colour);
        mark.format.setProperty(QTextFormat::FullWidthSelection, true);
        marks << mark;
        const bool hasValue = !foundValue && line.contains('"' + value + '"');
        if (marks.size() == 1 || hasValue)
            target = mark.cursor;
        foundValue = foundValue || hasValue;
    }
    box->setExtraSelections(marks);
    if (!target.isNull()) {
        box->setTextCursor(target);
        box->centerCursor();
    }
}

QString counted(qsizetype count, const QString &one, const QString &many)
{
    return QLocale().toString(count) + " " + (count == 1 ? one : many);
}
}

ChangesView::ChangesView(QWidget *parent)
    : QWidget(parent)
    , summary(new QLabel)
    , filter(new QLineEdit)
    , tree(new QTreeWidget)
    , file(new QLabel)
    , beforeCode(createCodeBox("Original"))
    , afterCode(createCodeBox("Modified"))
{
    filter->setPlaceholderText("Filter changes");
    filter->setClearButtonEnabled(true);
    tree->setHeaderLabels({"Change", "Original", "Modified"});
    tree->setUniformRowHeights(true);
    tree->setColumnWidth(0, 340);
    tree->setColumnWidth(1, 130);
    file->setTextFormat(Qt::PlainText);
    file->setTextInteractionFlags(Qt::TextSelectableByMouse);
    file->setWordWrap(true);

    auto *codeBoxes = new QSplitter;
    codeBoxes->addWidget(beforeCode);
    codeBoxes->addWidget(afterCode);

    auto *codeSide = new QWidget;
    auto *codeLayout = new QVBoxLayout(codeSide);
    codeLayout->setContentsMargins(0, 0, 0, 0);
    codeLayout->addWidget(file);
    codeLayout->addWidget(codeBoxes, 1);

    auto *splitter = new QSplitter(Qt::Vertical);
    splitter->addWidget(tree);
    splitter->addWidget(codeSide);
    splitter->setStretchFactor(0, 2);
    splitter->setStretchFactor(1, 1);

    auto *layout = new QVBoxLayout(this);
    layout->addWidget(summary);
    layout->addWidget(filter);
    layout->addWidget(splitter, 1);

    connect(tree, &QTreeWidget::currentItemChanged, this, &ChangesView::showSelectedChange);
    connect(filter, &QLineEdit::textChanged, this, &ChangesView::applyFilter);
}

ChangesView::~ChangesView()
{
    waiting = false;
    stopJob();
    if (thread) {
        thread->disconnect(this);
        thread->wait();
        delete thread;
    }
}

void ChangesView::setGame(const QString &newGameFolder, const QList<ModInfo> &newExtensions)
{
    stopJob();
    if (job)
        job->outdated = true;
    clear();
    gameFolder = newGameFolder;
    extensions = newExtensions;
    game.reset();
    uncounted.clear();
    for (const ModInfo &extension : extensions) {
        if (!extension.isOfficialDlc())
            uncounted << extension;
    }
    startNextJob();
}

void ChangesView::showMod(const ModInfo &mod)
{
    clearResults();
    summary->setText("Reading changes...");
    wanted = mod;
    waiting = true;
    stopJob();
    startNextJob();
}

void ChangesView::clear()
{
    waiting = false;
    clearResults();
    summary->clear();
}

void ChangesView::clearResults()
{
    tree->clear();
    changes.clear();
    showSelectedChange();
}

void ChangesView::stopJob()
{
    if (job)
        job->cancelled = true;
}

void ChangesView::startNextJob()
{
    if (thread)
        return;
    if (waiting) {
        waiting = false;
        startJob(wanted, true);
    } else if (!uncounted.isEmpty()) {
        startJob(uncounted.first(), false);
    }
}

void ChangesView::startJob(const ModInfo &mod, bool display)
{
    job = std::make_shared<Job>();
    job->mod = mod;
    job->display = display;
    job->game = game;

    thread = QThread::create([job = job, folder = gameFolder, extensions = extensions] {
        CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        if (!job->game)
            job->game = std::make_shared<GameData>(folder, extensions);
        job->changes = readModChanges(*job->game, job->mod, job->cancelled);
        CoUninitialize();
    });
    connect(thread, &QThread::finished, this, &ChangesView::finishJob);
    thread->start(display ? QThread::NormalPriority : QThread::LowPriority);
}

void ChangesView::finishJob()
{
    thread->deleteLater();
    thread = nullptr;
    const std::shared_ptr<Job> finished = std::move(job);
    if (!finished->outdated)
        game = finished->game;

    if (!finished->cancelled) {
        const QString folder = finished->mod.folder;
        const auto applied = std::count_if(finished->changes.cbegin(), finished->changes.cend(),
                                           [](const ModChange &change) { return change.kind != notAppliedKind; });
        uncounted.removeIf([&](const ModInfo &mod) { return mod.folder == folder; });
        if (finished->display)
            showChanges(finished->changes);
        emit changesCounted(folder, int(applied));
    }
    startNextJob();
}

void ChangesView::showChanges(const QList<ModChange> &newChanges)
{
    changes = newChanges;

    QMap<QString, QMap<QString, QList<int>>> grouped;
    QSet<QString> files;
    qsizetype notApplied = 0;
    for (int i = 0; i < changes.size(); ++i) {
        const ModChange &change = changes[i];
        const bool applied = change.kind != notAppliedKind;
        grouped[(applied ? "0" : "1") + change.kind][change.item] << i;
        if (applied)
            files << change.file;
        else
            ++notApplied;
    }

    QList<QTreeWidgetItem *> kinds;
    for (auto kind = grouped.cbegin(); kind != grouped.cend(); ++kind) {
        auto *kindItem = new QTreeWidgetItem;
        qsizetype total = 0;
        for (auto item = kind->cbegin(); item != kind->cend(); ++item) {
            const QList<int> &rows = item.value();
            total += rows.size();
            QTreeWidgetItem *parent = kindItem;
            if (rows.size() > 1)
                parent = new QTreeWidgetItem(kindItem, {QString("%1 (%2)").arg(item.key()).arg(rows.size())});
            for (int row : rows) {
                const ModChange &change = changes[row];
                QString title = change.what;
                if (rows.size() == 1)
                    title = title.isEmpty() ? change.item : change.item + ": " + title;
                auto *line = new QTreeWidgetItem(parent, {title, change.before, change.after});
                line->setData(0, Qt::UserRole, row);
                for (int column = 0; column < 3; ++column)
                    line->setToolTip(column, line->text(column).toHtmlEscaped());
            }
        }
        kindItem->setText(0, QString("%1 (%2)").arg(kind.key().mid(1), QLocale().toString(total)));
        kinds << kindItem;
    }
    tree->addTopLevelItems(kinds);
    if (kinds.size() == 1 || changes.size() < 40) {
        for (QTreeWidgetItem *kind : kinds)
            kind->setExpanded(true);
    }

    if (changes.isEmpty()) {
        summary->setText("This mod has no files besides content.xml, so it changes nothing.");
    } else {
        QString text = counted(changes.size() - notApplied, "change", "changes") + " in "
            + counted(files.size(), "file", "files");
        if (notApplied > 0)
            text += ". " + counted(notApplied, "more is not applied", "more are not applied");
        summary->setText(text);
    }
    applyFilter();
}

void ChangesView::showSelectedChange()
{
    const QTreeWidgetItem *item = tree->currentItem();
    const QVariant row = item ? item->data(0, Qt::UserRole) : QVariant();
    if (!row.isValid()) {
        file->setText("Click a change to see its code.");
        for (QPlainTextEdit *box : {beforeCode, afterCode}) {
            box->clear();
            box->setExtraSelections({});
        }
        return;
    }
    const ModChange &change = changes[row.toInt()];
    file->setText(change.note.isEmpty() ? change.file : change.file + "\n" + change.note);
    beforeCode->setExtraSelections({});
    afterCode->setExtraSelections({});
    beforeCode->setPlainText(change.beforeCode);
    afterCode->setPlainText(change.afterCode);
    if (!change.beforeCode.isEmpty() && !change.afterCode.isEmpty()) {
        markLines(beforeCode, change.afterCode, change.before, QColor(255, 215, 215));
        markLines(afterCode, change.beforeCode, change.after, QColor(210, 245, 210));
    }
}

void ChangesView::applyFilter()
{
    const QString wantedText = filter->text().trimmed();
    const auto matches = [&](const QTreeWidgetItem *item) {
        for (int column = 0; column < 3; ++column) {
            if (item->text(column).contains(wantedText, Qt::CaseInsensitive))
                return true;
        }
        const QVariant row = item->data(0, Qt::UserRole);
        return row.isValid() && changes[row.toInt()].file.contains(wantedText, Qt::CaseInsensitive);
    };

    tree->setUpdatesEnabled(false);
    for (int k = 0; k < tree->topLevelItemCount(); ++k) {
        QTreeWidgetItem *kind = tree->topLevelItem(k);
        bool kindVisible = false;
        for (int i = 0; i < kind->childCount(); ++i) {
            QTreeWidgetItem *item = kind->child(i);
            const bool itemMatches = matches(item);
            bool visible = itemMatches;
            for (int c = 0; c < item->childCount(); ++c) {
                const bool childVisible = itemMatches || matches(item->child(c));
                item->child(c)->setHidden(!childVisible);
                visible = visible || childVisible;
            }
            item->setHidden(!visible);
            kindVisible = kindVisible || visible;
        }
        kind->setHidden(!kindVisible);
        if (!wantedText.isEmpty() && kindVisible)
            kind->setExpanded(true);
    }
    tree->setUpdatesEnabled(true);
}
