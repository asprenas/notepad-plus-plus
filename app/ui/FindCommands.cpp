// Find / Replace / Mark / Find in Files (phase 3, P3-01..04): upstream FindReplaceDlg actions
// (processFindNext, processReplace, processAll, findAllIn, findInFiles, replaceInFiles) on the
// core search engine, results in the Search results panel.
#include "MainWindow.h"

#include "DialogTranslator.h"

#include "docking/DockManager.h"
#include "editor/EditorPane.h"
#include "menu/ActionRegistry.h"
#include "menu/CommandIds.h"
#include "panels/ProjectPanel.h"
#include "search/FindReplaceDialog.h"
#include "search/SearchResultsPanel.h"

#include "core/search/Search.h"
#include "core/util/StringUtil.h"
#include "core/util/PathUtil.h"

#include <Scintilla.h>
#include <ScintillaEditBase.h>

#include <QApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QLabel>
#include <QVBoxLayout>
#include <QRadioButton>
#include <QGroupBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QEventLoop>
#include <QProgressDialog>
#include <QTimer>

namespace npp::ui {

using namespace npp::core;
using namespace cmd;
using Action = FindReplaceDialog::Action;
using Status = FindReplaceDialog::Status;

namespace {

QString q(const std::string& s) { return QString::fromStdString(s); }
constexpr char kPanelSearchResults[] = "npp.searchResults";
constexpr int kFoundStyle = 31; // SCE_UNIVERSAL_FOUND_STYLE
constexpr int kMarkBookmark = 20;

} // namespace

// Runs `f` with the document of `b` in the scratch editor (operations on documents not shown)
template <class F>
auto MainWindow::withDocument(Buffer* b, F&& f)
{
    ScintillaEditBase* e = m_scratchWidget;
    const sptr_t prev = e->send(SCI_GETDOCPOINTER);
    e->send(SCI_ADDREFDOCUMENT, 0, prev);
    e->send(SCI_SETDOCPOINTER, 0, b->document);
    e->send(SCI_SETCODEPAGE, SC_CP_UTF8);
    struct Restore {
        ScintillaEditBase* e;
        sptr_t prev;
        ~Restore()
        {
            e->send(SCI_SETDOCPOINTER, 0, prev);
            e->send(SCI_RELEASEDOCUMENT, 0, prev);
        }
    } restore{e, prev};
    return f(static_cast<const IEditor&>(*m_scratch));
}

FindReplaceDialog* MainWindow::findDialog()
{
    if (!m_findDialog) {
        m_findDialog = new FindReplaceDialog(this);
        m_findDialog->loadHistory(m_config.findHistory);
        m_findDialog->translate(dialogLanguage());
        connect(m_findDialog, &FindReplaceDialog::actionRequested, this, [this](FindReplaceDialog::Action a) { runFindAction(static_cast<int>(a)); });
    }
    return m_findDialog;
}

SearchResultsPanel* MainWindow::searchResults(bool showIt)
{
    if (!m_searchResults) {
        m_searchResults = new SearchResultsPanel;
        m_searchResults->setNativeLanguage(&m_nativeLang);
        m_searchResults->setOneEntryPerLine(m_config.gui.finderShowOnlyOneEntryPerFoundLine);
        m_searchResults->applyStyles(m_langs, m_styles, m_applyOptions);
        connect(m_searchResults, &SearchResultsPanel::findInResultsRequested, this, [this] {
            QDialog dlg(this);
            dlg.setWindowTitle(tr("Find in Search Results"));
            auto* text = new QLineEdit(findDialog()->options().findWhat.empty() ? QString() : q(findDialog()->options().findWhat));
            auto* matchCase = new QCheckBox(tr("Match case"));
            auto* word = new QCheckBox(tr("Match whole word only"));
            auto* modeBox = new QGroupBox(tr("Search Mode"));
            auto* normal = new QRadioButton(tr("Normal")), *extended = new QRadioButton(tr("Extended (\\n, \\r, \\t, \\0, \\x...)")),
                 *regex = new QRadioButton(tr("Regular expression"));
            normal->setChecked(true);
            auto* modeLayout = new QVBoxLayout(modeBox);
            for (QRadioButton* r : {normal, extended, regex})
                modeLayout->addWidget(r);
            auto* form = new QFormLayout(&dlg);
            auto* findLabel = new QLabel(tr("Find what :"));
            findLabel->setBuddy(text);
            form->addRow(findLabel, text);
            form->addRow(matchCase);
            form->addRow(word);
            form->addRow(modeBox);
            auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
            buttons->button(QDialogButtonBox::Ok)->setText(tr("Find all"));
            form->addRow(buttons);
            for (auto [w, id] : std::initializer_list<std::pair<QWidget*, int>>{
                     {buttons->button(QDialogButtonBox::Ok), 1}, {buttons->button(QDialogButtonBox::Cancel), 2}, {findLabel, 1711},
                     {word, 1714}, {matchCase, 1715}, {modeBox, 1716}, {normal, 1717}, {extended, 1718}, {regex, 1719}})
                setControlId(w, id);
            translateDialog(&dlg, dialogLanguage(), "FindInFinder");
            connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
            connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
            if (dlg.exec() != QDialog::Accepted || text->text().isEmpty())
                return;
            SearchOptions o;
            o.findWhat = text->text().toStdString();
            o.matchCase = matchCase->isChecked();
            o.wholeWord = word->isChecked();
            o.type = regex->isChecked() ? SearchType::Regex : extended->isChecked() ? SearchType::Extended : SearchType::Normal;
            m_searchResults->findInResults(o);
        });
        connect(m_searchResults, &SearchResultsPanel::activated, this,
                [this](const QString& file, intptr_t start, intptr_t end, int line, bool lineRelative) {
                    openSearchResult(file, start, end, line, lineRelative);
                });
        m_dock->addPanel({kPanelSearchResults, miscString("find-result-caption", "Search results"), {}, DockArea::Bottom, true, false},
                         m_searchResults);
    }
    if (showIt)
        m_dock->showPanel(kPanelSearchResults, false);
    return m_searchResults;
}

void MainWindow::openSearchResult(const QString& file, intptr_t start, intptr_t end, int line, bool lineRelative)
{
    Buffer* b = nullptr;
    for (const auto& buf : m_files->buffers()) // untitled documents are identified by their name
        if ((buf->isUntitled() ? q(buf->untitledName) : q(buf->path)) == file || (!buf->isUntitled() && QFileInfo(q(buf->path)) == QFileInfo(file)))
            b = buf.get();
    if (!b)
        b = openFile(file);
    if (!b)
        return;
    EditorPane* p = paneShowing(b->id);
    if (!p) {
        showBuffer(b, currentPane());
        p = currentPane();
    }
    p->activate(b->id);
    setActivePane(p);
    ScintillaEditBase* e = p->editor();
    if (lineRelative) {
        const auto base = e->send(SCI_POSITIONFROMLINE, static_cast<uptr_t>(line - 1));
        start += base;
        end += base;
    }
    e->send(SCI_ENSUREVISIBLE, static_cast<uptr_t>(e->send(SCI_LINEFROMPOSITION, static_cast<uptr_t>(start))));
    e->send(SCI_SETSEL, static_cast<uptr_t>(start), end);
    e->send(SCI_SCROLLRANGE, static_cast<uptr_t>(end), start);
}

// Upstream processFindNext: from the selection end (or start when searching up), selects the match
bool MainWindow::findNextInCurrent(const SearchOptions& o, bool showStatus)
{
    if (o.findWhat.empty())
        return false;
    const IEditor& e = currentPane()->adapter();
    ScintillaEditBase* ed = currentPane()->editor();
    const intptr_t from = o.directionDown ? ed->send(SCI_GETSELECTIONEND) : ed->send(SCI_GETSELECTIONSTART);
    const auto m = findNext(e, o, from);
    if (!m) {
        if (showStatus && m_findDialog)
            m_findDialog->setStatus(miscString("find-status-cannot-find", "Find: Can't find the text \"$STR_REPLACE$\"")
                                        .replace(QStringLiteral("$STR_REPLACE$"), q(o.findWhat)), Status::Failed);
        if (!m_findDialog || !m_findDialog->isVisible())
            QApplication::beep();
        return false;
    }
    ed->send(SCI_ENSUREVISIBLE, static_cast<uptr_t>(ed->send(SCI_LINEFROMPOSITION, static_cast<uptr_t>(m->start))));
    if (o.directionDown)
        ed->send(SCI_SETSEL, static_cast<uptr_t>(m->start), m->end);
    else
        ed->send(SCI_SETSEL, static_cast<uptr_t>(m->end), m->start);
    ed->send(SCI_SCROLLRANGE, static_cast<uptr_t>(m->end), m->start);
    if (showStatus && m_findDialog)
        m_findDialog->setStatus(m->wrapped ? (o.directionDown ? miscString("find-status-end-reached", "Find: Reached document end, first occurrence from the top found.")
                                                              : miscString("find-status-top-reached", "Find: Reached document beginning, first occurrence from the bottom found."))
                                           : QString(),
                                m->wrapped ? Status::Warning : Status::Normal);
    return true;
}

// Find All in a set of documents -> results panel. Returns the number of hits.
int MainWindow::findAllToPanel(const SearchOptions& o, const std::vector<Buffer*>& buffers, bool inSelection)
{
    SearchResultsPanel* panel = searchResults(true);
    panel->beginSearch(o.findWhat);
    int total = 0;
    for (Buffer* b : buffers) {
        const std::string name = b->isUntitled() ? b->untitledName : b->path;
        auto collect = [&](const IEditor& e) {
            intptr_t start = 0, end = -1;
            if (inSelection) {
                start = e.send(SCI_GETSELECTIONSTART);
                end = e.send(SCI_GETSELECTIONEND);
            }
            const auto matches = findAll(e, o, start, end);
            if (matches.empty())
                return 0;
            panel->addFile(name);
            const auto totalLines = static_cast<size_t>(e.send(SCI_GETLINECOUNT));
            for (const SearchMatch& m : matches) {
                const auto line = e.send(SCI_LINEFROMPOSITION, static_cast<uptr_t>(m.start));
                const auto ls = e.send(SCI_POSITIONFROMLINE, static_cast<uptr_t>(line));
                const auto le = e.send(SCI_GETLINEENDPOSITION, static_cast<uptr_t>(line));
                const auto endInLine = std::min(m.end, le);
                panel->addHit(name, static_cast<size_t>(line + 1), e.textRange(ls, le), static_cast<size_t>(m.start - ls),
                              static_cast<size_t>(endInLine - ls), {m.start, m.end}, totalLines);
            }
            panel->endFile(static_cast<int>(matches.size()));
            return static_cast<int>(matches.size());
        };
        EditorPane* p = paneShowing(b->id);
        total += (p && p->current() == b->id) ? collect(p->adapter()) : withDocument(b, collect);
    }
    panel->endSearch(total, static_cast<int>(buffers.size()), !inSelection);
    return total;
}

std::vector<Buffer*> MainWindow::openBuffersInTabOrder() const
{
    std::vector<Buffer*> out;
    for (const auto& [id, p] : allTabs())
        if (Buffer* b = buffer(id); b && std::find(out.begin(), out.end(), b) == out.end())
            out.push_back(b);
    return out;
}

void MainWindow::runFindAction(int actionValue)
{
    const auto a = static_cast<Action>(actionValue);
    FindReplaceDialog* d = findDialog();
    const SearchOptions o = d->options();
    if (o.findWhat.empty() && a != Action::ClearMarks && a != Action::CopyMarked)
        return;
    d->addToHistory();
    recordFindAction(actionValue);
    ScintillaEditBase* ed = currentPane()->editor();
    const IEditor& e = currentPane()->adapter();
    const bool inSel = d->inSelection() && ed->send(SCI_GETSELECTIONSTART) != ed->send(SCI_GETSELECTIONEND);
    const intptr_t selStart = inSel ? ed->send(SCI_GETSELECTIONSTART) : 0, selEnd = inSel ? ed->send(SCI_GETSELECTIONEND) : -1;
    const bool readOnly = ed->send(SCI_GETREADONLY) != 0;
    // Upstream status strings (nativeLang <MiscStrings> find-status-*): "1" and "$INT_REPLACE$" forms
    const auto counted = [this](int n, const char* oneId, const char* one, const char* nbId, const char* nb) {
        return n == 1 ? miscString(oneId, one) : miscString(nbId, nb).replace(QStringLiteral("$INT_REPLACE$"), QString::number(n));
    };
    const QString scope = QStringLiteral(" ") + (inSel ? miscString("find-status-scope-selection", "in selected text")
                                                       : miscString("find-status-scope-all", "in entire file"));
    // Port-only hit counts (no upstream string): singular / plural sources for the .ts files
    const auto hits = [](int n, const QString& one, const QString& many) { return n == 1 ? one : many.arg(n); };

    switch (a) {
    case Action::FindNext:
        findNextInCurrent(o, true);
        break;
    case Action::Count: {
        const int n = static_cast<int>(findAll(e, o, selStart, selEnd).size());
        d->setStatus(counted(n, "find-status-count-1-match", "Count: 1 match", "find-status-count-nb-matches", "Count: $INT_REPLACE$ matches") + scope,
                     n ? Status::Normal : Status::Failed);
        break;
    }
    case Action::FindAllCurrent: {
        Buffer* b = currentBuffer();
        const int n = b ? findAllToPanel(o, {b}, inSel) : 0;
        d->setStatus(hits(n, tr("Find All in Current Document: 1 hit"), tr("Find All in Current Document: %1 hits")), n ? Status::Normal : Status::Failed);
        break;
    }
    case Action::FindAllOpen: {
        const int n = findAllToPanel(o, openBuffersInTabOrder(), false);
        d->setStatus(hits(n, tr("Find All in All Opened Documents: 1 hit"), tr("Find All in All Opened Documents: %1 hits")), n ? Status::Normal : Status::Failed);
        break;
    }
    case Action::Replace: {
        if (readOnly) {
            d->setStatus(miscString("find-status-replace-readonly", "Replace: Cannot replace text. The current document is read only"), Status::Failed);
            break;
        }
        // upstream processReplace: replace the current selection if it is a match, then find the next one
        const intptr_t s = ed->send(SCI_GETSELECTIONSTART), en = ed->send(SCI_GETSELECTIONEND);
        SearchOptions down = o;
        down.directionDown = true;
        down.wrap = false;
        if (s != en) {
            const auto m = findNext(e, down, s, FindNextType::FindNextForReplace);
            if (m && m->start == s && m->end == en) {
                const intptr_t after = replaceMatch(e, o, *m);
                ed->send(SCI_SETSEL, static_cast<uptr_t>(after), after);
                if (!o.directionDown)
                    ed->send(SCI_SETSEL, static_cast<uptr_t>(m->start), m->start);
            }
        }
        if (findNextInCurrent(o, true))
            d->setStatus(miscString("find-status-replaced-next-found", "Replace: 1 occurrence was replaced. The next occurrence found."));
        else
            d->setStatus(miscString("find-status-replace-not-found", "Replace: no occurrence was found"), Status::Failed);
        break;
    }
    case Action::ReplaceAll: {
        if (readOnly) {
            d->setStatus(miscString("find-status-replaceall-readonly", "Replace All: Cannot replace text. The current document is read only"), Status::Failed);
            break;
        }
        const int n = replaceAll(e, o, selStart, selEnd);
        d->setStatus(counted(n, "find-status-replaceall-1-replaced", "Replace All: 1 occurrence was replaced", "find-status-replaceall-nb-replaced",
                             "Replace All: $INT_REPLACE$ occurrences were replaced") + scope,
                     n ? Status::Normal : Status::Failed);
        break;
    }
    case Action::ReplaceAllOpen: {
        int total = 0;
        for (Buffer* b : openBuffersInTabOrder()) {
            if (b->isReadOnly())
                continue;
            EditorPane* p = paneShowing(b->id);
            total += (p && p->current() == b->id) ? replaceAll(p->adapter(), o) : withDocument(b, [&o](const IEditor& x) { return replaceAll(x, o); });
        }
        d->setStatus(counted(total, "find-status-replaceinopenedfiles-1-replaced", "Replace in Opened Files: 1 occurrence was replaced",
                             "find-status-replaceinopenedfiles-nb-replaced", "Replace in Opened Files: $INT_REPLACE$ occurrences were replaced"),
                     total ? Status::Normal : Status::Failed);
        break;
    }
    case Action::FindInProjects:
    case Action::ReplaceInProjects: {
        // upstream findInProjects: the files of the checked Project Panels, filtered by the filters
        const bool replacing = a == Action::ReplaceInProjects;
        std::vector<std::string> files;
        std::vector<std::string> patterns = tokenize(replaceAll(d->filters().toStdString(), ";", " "), ' ');
        if (patterns.empty() || allPatternsAreExclusion(patterns))
            patterns.insert(patterns.begin(), "*.*");
        for (int i = 0; i < 3; ++i)
            if (d->projectPanelChecked(i))
                for (const QString& f : m_projectPanels[static_cast<size_t>(i)]->allFiles())
                    if (QFileInfo::exists(f) && matchInList(fileNameOf(f.toStdString()), patterns)
                        && std::find(files.begin(), files.end(), f.toStdString()) == files.end())
                        files.push_back(f.toStdString());
        if (files.empty()) {
            d->setStatus(tr("Find in Projects: no file to search (check a Project Panel with files)."), Status::Failed);
            break;
        }
        if (replacing) {
            const auto t = m_nativeLang.messageBox("ReplaceInProjects", "Are you sure you want to replace all occurrences in the selected projects?",
                                                   "Are you sure?");
            if (QMessageBox::question(this, q(t.title), q(t.message)) != QMessageBox::Yes)
                break;
        }
        const int n = runFindInFiles({}, o, replacing, &files);
        if (n >= 0)
            d->setStatus(replacing ? hits(n, tr("Replace in Projects: 1 occurrence was replaced"), tr("Replace in Projects: %1 occurrences were replaced"))
                                   : hits(n, tr("Find in Projects: 1 hit"), tr("Find in Projects: %1 hits")),
                         n ? Status::Normal : Status::Failed);
        else
            d->setStatus(tr("The search was cancelled."), Status::Warning);
        break;
    }
    case Action::FindInFiles:
    case Action::ReplaceInFiles: {
        const bool replacing = a == Action::ReplaceInFiles;
        FindInFilesOptions fo;
        fo.directory = QDir::fromNativeSeparators(d->directory()).toStdString();
        fo.filters = d->filters().isEmpty() ? "*.*" : d->filters().toStdString();
        fo.recursive = d->recursive();
        fo.includeHidden = d->includeHidden();
        if (fo.directory.empty() || !pathExists(fo.directory, PathKind::Directory)) {
            d->setStatus(tr("Find in Files: The directory is not valid."), Status::Failed);
            break;
        }
        if (replacing) {
            const auto t = m_nativeLang.messageBox("ReplaceInFiles", "Are you sure you want to replace all occurrences in :\n\"$STR_REPLACE1$\"\nfor file type :\n$STR_REPLACE2$",
                                                   "Are you sure?", 0, fo.directory);
            QString msg = q(t.message);
            msg.replace(QStringLiteral("$STR_REPLACE1$"), q(fo.directory)).replace(QStringLiteral("$STR_REPLACE2$"), q(fo.filters));
            if (QMessageBox::question(this, q(t.title), msg) != QMessageBox::Yes)
                break;
        }
        int n = runFindInFiles(fo, o, replacing);
        if (n >= 0)
            d->setStatus(replacing ? counted(n, "find-status-replaceinfiles-1-replaced", "Replace in Files: 1 occurrence was replaced",
                                             "find-status-replaceinfiles-nb-replaced", "Replace in Files: $INT_REPLACE$ occurrences were replaced")
                                   : hits(n, tr("Find in Files: 1 hit"), tr("Find in Files: %1 hits")),
                         n ? Status::Normal : Status::Failed);
        else
            d->setStatus(tr("The search was cancelled."), Status::Warning);
        break;
    }
    case Action::MarkAll: {
        if (d->purgeBeforeMark()) {
            ed->send(SCI_SETINDICATORCURRENT, kFoundStyle);
            ed->send(SCI_INDICATORCLEARRANGE, 0, ed->send(SCI_GETLENGTH));
            if (d->bookmarkLine())
                ed->send(SCI_MARKERDELETEALL, kMarkBookmark);
        }
        const auto matches = findAll(e, o, selStart, selEnd);
        ed->send(SCI_SETINDICATORCURRENT, kFoundStyle);
        for (const SearchMatch& m : matches) {
            ed->send(SCI_INDICATORFILLRANGE, static_cast<uptr_t>(m.start), m.end - m.start);
            if (d->bookmarkLine())
                ed->send(SCI_MARKERADD, static_cast<uptr_t>(ed->send(SCI_LINEFROMPOSITION, static_cast<uptr_t>(m.start))), kMarkBookmark);
        }
        const int n = static_cast<int>(matches.size());
        d->setStatus(counted(n, "find-status-mark-1-match", "Mark: 1 match", "find-status-mark-nb-matches", "Mark: $INT_REPLACE$ matches") + scope,
                     n ? Status::Normal : Status::Failed);
        break;
    }
    case Action::ClearMarks:
        ed->send(SCI_SETINDICATORCURRENT, kFoundStyle);
        ed->send(SCI_INDICATORCLEARRANGE, 0, ed->send(SCI_GETLENGTH));
        d->setStatus({});
        break;
    case Action::CopyMarked:
        m_actions->trigger(IDM_SEARCH_MARKEDTOCLIP);
        break;
    }
}

// Find / Replace in Files with a cancellable progress window; the event loop keeps running
// between files so the UI does not freeze. Returns the hits / replacements, -1 if cancelled.
// Runs work(0..count-1) in time slices of ~25 ms from a nested event loop: between slices the
// event loop runs normally (paint, input, Cancel button). A loop of processEvents() calls does not
// work as well: on Windows, posted events and timers are starved while the loop stays busy.
// Returns false if cancelled.
bool MainWindow::runInSlices(size_t count, const std::function<void(size_t)>& work, QProgressDialog& progress,
                             const std::function<QString(size_t)>& label)
{
    progress.setMaximum(static_cast<int>(count));
    size_t next = 0;
    bool cancelled = false;
    QEventLoop loop;
    QTimer step;
    step.setSingleShot(true);
    connect(&step, &QTimer::timeout, &loop, [&] {
        QElapsedTimer slice;
        slice.start();
        while (next < count && slice.elapsed() < 25) {
            if (progress.wasCanceled()) {
                cancelled = true;
                break;
            }
            work(next++);
        }
        progress.setValue(static_cast<int>(next));
        if (next < count)
            progress.setLabelText(label(next));
        if (cancelled || progress.wasCanceled() || next >= count) {
            cancelled = cancelled || (next < count && progress.wasCanceled());
            loop.quit();
        } else {
            step.start(0);
        }
    });
    step.start(0);
    loop.exec();
    return !cancelled;
}

// Find / Replace in Files with a cancellable progress window; the UI keeps running.
// Returns the hits / replacements, -1 if cancelled.
int MainWindow::runFindInFiles(const FindInFilesOptions& fo, const SearchOptions& o, bool replacing,
                               const std::vector<std::string>* fileList)
{
    QProgressDialog progress(replacing ? miscString("replace-in-files-progress-title", "Replace In Files progress...")
                                       : miscString("find-in-files-progress-title", "Find In Files progress..."), tr("Cancel"), 0, 1, this);
    // determinate range from the start: a 0..0 range is a busy indicator, whose animation timer event
    // the work would then run inside of (posted events, i.e. repaints, are deferred until it returns)
    progress.setWindowModality(Qt::WindowModal);
    progress.setMinimumDuration(500);
    progress.setAutoReset(false);
    progress.setAutoClose(false);

    // listing (one call per folder can be slow on 10k files): cancellable, the event loop runs between folders
    progress.setLabelText(tr("Collecting files..."));
    QElapsedTimer pump;
    pump.start();
    const std::vector<std::string> files = fileList ? *fileList : listFilesToSearch(fo, [&](size_t found) {
        if (pump.elapsed() > 50) {
            progress.setLabelText(tr("Collecting files... %1").arg(found));
            QCoreApplication::processEvents();
            pump.restart();
        }
        return !progress.wasCanceled();
    });
    if (progress.wasCanceled())
        return -1;
    auto label = [&files](size_t i) { return QDir::toNativeSeparators(q(files[i])); };

    if (replacing) {
        // Notepad_plus::replaceInFiles: an opened file is replaced in its document (unsaved changes
        // included, unless "ignore unsaved changes") and saved; the others are loaded, replaced, saved
        int total = 0;
        const bool done = runInSlices(files.size(), [&](size_t i) {
            const std::string& f = files[i];
            Buffer* b = m_config.gui.fifIgnoreUnsavedChanges ? nullptr : m_files->findByPath(f);
            if (b) {
                EditorPane* p = paneShowing(b->id);
                const int n = (p && p->current() == b->id) ? replaceAll(p->adapter(), o) : withDocument(b, [&o](const IEditor& x) { return replaceAll(x, o); });
                total += n;
                if (n)
                    saveBuffer(b, false);
            } else {
                watchFile(f, false);
                total += replaceInFiles(*m_files, {f}, o);
                watchFile(f, true);
            }
        }, progress, label);
        return done ? total : -1;
    }

    std::vector<LineHit> hits;
    const bool done = runInSlices(files.size(), [&](size_t i) {
        auto h = findInFiles(*m_files, {files[i]}, o);
        hits.insert(hits.end(), std::make_move_iterator(h.begin()), std::make_move_iterator(h.end()));
    }, progress, label);
    progress.close();

    SearchResultsPanel* panel = searchResults(true);
    panel->beginSearch(o.findWhat);
    int total = 0;
    std::string currentFile;
    int fileHits = 0;
    for (const LineHit& h : hits) {
        if (h.file != currentFile) {
            if (!currentFile.empty())
                panel->endFile(fileHits);
            currentFile = h.file;
            fileHits = 0;
            panel->addFile(QDir::toNativeSeparators(q(h.file)).toStdString());
        }
        for (const auto& [s, en] : h.ranges) {
            panel->addHit(h.file, h.line, h.text, s, en, {static_cast<intptr_t>(s), static_cast<intptr_t>(en)}, h.line, true);
            ++fileHits;
            ++total;
        }
    }
    if (!currentFile.empty())
        panel->endFile(fileHits);
    panel->endSearch(total, static_cast<int>(files.size()), true);
    return done ? total : -1;
}

void MainWindow::registerFindCommands()
{
    ActionRegistry* r = m_actions;
    auto selectedOrWord = [this]() -> QString {
        ScintillaEditBase* e = currentPane()->editor();
        auto s = e->send(SCI_GETSELECTIONSTART), en = e->send(SCI_GETSELECTIONEND);
        if (s == en)
            return {};
        const std::string t = currentPane()->adapter().textRange(s, en);
        return t.find_first_of("\r\n") == std::string::npos ? q(t) : QString();
    };
    auto showTab = [this, selectedOrWord](FindReplaceDialog::Tab t) {
        FindReplaceDialog* d = findDialog();
        if (t == FindReplaceDialog::FindInFilesTab && d->directory().isEmpty())
            if (const Buffer* b = currentBuffer(); b && !b->isUntitled())
                d->setDirectory(QFileInfo(q(b->path)).absolutePath());
        d->showTab(t, selectedOrWord());
    };
    r->setHandler(IDM_SEARCH_FIND, {[showTab] { showTab(FindReplaceDialog::FindTab); }});
    r->setHandler(IDM_SEARCH_REPLACE, {[showTab] { showTab(FindReplaceDialog::ReplaceTab); }});
    r->setHandler(IDM_SEARCH_FINDINFILES, {[showTab] { showTab(FindReplaceDialog::FindInFilesTab); }});
    r->setHandler(IDM_SEARCH_MARK, {[showTab] { showTab(FindReplaceDialog::MarkTab); }});
    for (bool next : {true, false})
        r->setHandler(next ? IDM_SEARCH_FINDNEXT : IDM_SEARCH_FINDPREV, {[this, next] {
            SearchOptions o = findDialog()->options();
            o.directionDown = next;
            if (o.findWhat.empty())
                m_actions->trigger(IDM_SEARCH_FIND);
            else
                findNextInCurrent(o, true);
        }});
    for (bool next : {true, false})
        r->setHandler(next ? IDM_SEARCH_SETANDFINDNEXT : IDM_SEARCH_SETANDFINDPREV, {[this, next, selectedOrWord] {
            QString t = selectedOrWord();
            if (t.isEmpty()) { // the word at the caret
                ScintillaEditBase* e = currentPane()->editor();
                const auto c = e->send(SCI_GETCURRENTPOS);
                t = q(currentPane()->adapter().textRange(e->send(SCI_WORDSTARTPOSITION, static_cast<uptr_t>(c), 1), e->send(SCI_WORDENDPOSITION, static_cast<uptr_t>(c), 1)));
            }
            if (t.isEmpty())
                return;
            FindReplaceDialog* d = findDialog();
            SearchOptions o = d->options();
            o.findWhat = t.toStdString();
            d->setOptions(o);
            o.directionDown = next;
            findNextInCurrent(o, false);
        }});
    for (bool next : {true, false}) // volatile: the selection / word, without touching the dialog
        r->setHandler(next ? IDM_SEARCH_VOLATILE_FINDNEXT : IDM_SEARCH_VOLATILE_FINDPREV, {[this, next, selectedOrWord] {
            QString t = selectedOrWord();
            ScintillaEditBase* e = currentPane()->editor();
            if (t.isEmpty()) {
                const auto c = e->send(SCI_GETCURRENTPOS);
                t = q(currentPane()->adapter().textRange(e->send(SCI_WORDSTARTPOSITION, static_cast<uptr_t>(c), 1), e->send(SCI_WORDENDPOSITION, static_cast<uptr_t>(c), 1)));
            }
            if (t.isEmpty())
                return;
            SearchOptions o;
            o.findWhat = t.toStdString();
            o.matchCase = m_config.gui.markAllMatchCase;
            o.wholeWord = m_config.gui.markAllWholeWord;
            o.directionDown = next;
            findNextInCurrent(o, false);
        }});
    r->setHandler(IDM_SEARCH_GOTONEXTFOUND, {[this] { searchResults(false)->gotoNextResult(true); }, [this] { return m_searchResults && m_searchResults->searchCount() > 0; }});
    r->setHandler(IDM_SEARCH_GOTOPREVFOUND, {[this] { searchResults(false)->gotoNextResult(false); }, [this] { return m_searchResults && m_searchResults->searchCount() > 0; }});
    r->setHandler(IDM_FOCUS_ON_FOUND_RESULTS, {[this] {
        searchResults(true)->view()->setFocus();
    }});
}

} // namespace npp::ui
