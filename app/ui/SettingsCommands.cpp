// Settings menu (phase 4): Preferences, UI language switch, applying changed settings at run time,
// import of themes. Style Configurator and Shortcut Mapper are in their own files.
#include "MainWindow.h"

#include "editor/EditorPane.h"
#include "menu/ActionRegistry.h"
#include "menu/CommandIds.h"
#include "ShortcutMapper.h"
#include "plugins/PluginHost.h"
#include "StyleConfigurator.h"
#include "prefs/PreferencesDialog.h"
#include "search/FindReplaceDialog.h"
#include "search/SearchResultsPanel.h"

#include "core/editor/AutoCompletion.h"
#include "core/util/PathUtil.h"

#include <Scintilla.h>
#include <ScintillaEditBase.h>

#include <QApplication>
#include <QFileDialog>
#include <QFileInfo>
#include <QMenuBar>
#include <QMessageBox>
#include <QStatusBar>
#include <QTimer>
#include <QToolBar>
#include <QUrl>
#include <QDesktopServices>
#include <map>
#include <QLibraryInfo>
#include <QTranslator>

namespace npp::ui {

using namespace npp::core;
using namespace cmd;

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }
}

std::string MainWindow::localizationDir() const { return pathAppend(m_dataDir, "localization"); }

// Upstream LocalizationSwitcher: the chosen file is copied to <settings>/nativeLang.xml
// (English: the file is removed and the built-in strings are used)
void MainWindow::setUiLanguage(const std::string& fileName)
{
    std::error_code ec;
    const fs::path target = pathFromUtf8(m_paths.nativeLangXml());
    if (fileName.empty() || QString::fromStdString(fileName).compare(QLatin1String("english.xml"), Qt::CaseInsensitive) == 0) {
        fs::remove(target, ec);
        m_nativeLang.clear();
    } else {
        fs::create_directories(target.parent_path(), ec);
        fs::copy_file(pathFromUtf8(pathAppend(localizationDir(), fileName)), target, fs::copy_options::overwrite_existing, ec);
        m_nativeLang.loadFile(m_paths.nativeLangXml());
    }
    m_currentLanguageFile = fileName;
    loadQtTranslation();
    // The widgets get LanguageChange as a posted event, and QDialogButtonBox then resets its standard
    // buttons to Qt's text. Deliver it now, before the dialogs get their nativeLang texts.
    QCoreApplication::sendPostedEvents(nullptr, QEvent::LanguageChange);
    QApplication::setLayoutDirection(m_nativeLang.isRTL() ? Qt::RightToLeft : Qt::LeftToRight);
    rebuildMenus();
    if (m_findDialog)
        m_findDialog->translate(dialogLanguage());
    if (m_prefs) {
        m_prefs->translate();
        m_prefs->reload(); // language selector shows the new language
    }
    updateTitleAndStatus();
    pluginNotify(NPPN_NATIVELANGCHANGED);
}

// Qt's own strings (standard buttons, file dialogs, message boxes) in the UI language:
// qtbase_<code>.qm from <app>/translations or the Qt installation. Also the port's own strings.
void MainWindow::loadQtTranslation()
{
    static const std::map<std::string, const char*> kCodes = {
        {"arabic.xml", "ar"}, {"bulgarian.xml", "bg"}, {"catalan.xml", "ca"}, {"czech.xml", "cs"}, {"danish.xml", "da"},
        {"german.xml", "de"}, {"spanish.xml", "es"}, {"spanish_ar.xml", "es"}, {"farsi.xml", "fa"}, {"finnish.xml", "fi"},
        {"french.xml", "fr"}, {"hebrew.xml", "he"}, {"croatian.xml", "hr"}, {"hungarian.xml", "hu"}, {"italian.xml", "it"},
        {"japanese.xml", "ja"}, {"georgian.xml", "ka"}, {"kazakh.xml", "kk"}, {"korean.xml", "ko"}, {"latvian.xml", "lv"},
        {"dutch.xml", "nl"}, {"nynorsk.xml", "nn"}, {"polish.xml", "pl"}, {"brazilian_portuguese.xml", "pt_BR"},
        {"russian.xml", "ru"}, {"slovak.xml", "sk"}, {"swedish.xml", "sv"}, {"turkish.xml", "tr"}, {"ukrainian.xml", "uk"},
        {"chineseSimplified.xml", "zh_CN"}, {"taiwaneseMandarin.xml", "zh_TW"}, {"hongKongCantonese.xml", "zh_TW"},
    };
    for (QTranslator** old : {&m_qtTranslator, &m_appTranslator})
        if (*old) {
            QCoreApplication::removeTranslator(*old);
            delete *old;
            *old = nullptr;
        }
    const auto it = m_nativeLang.isLoaded() ? kCodes.find(m_currentLanguageFile) : kCodes.end();
    if (it == kCodes.end())
        return;
    // The port's own strings (tr()): notepadpp-qt_<code>.qm embedded by qt_add_translations
    auto* app = new QTranslator(this);
    if (app->load(QStringLiteral(":/i18n/notepadpp-qt_") + QLatin1String(it->second))) {
        QCoreApplication::installTranslator(app);
        m_appTranslator = app;
    } else {
        delete app;
    }
    auto* t = new QTranslator(this);
    const QString file = QStringLiteral("qtbase_") + QLatin1String(it->second);
    if (t->load(file, QCoreApplication::applicationDirPath() + QStringLiteral("/translations"))
        || t->load(file, QLibraryInfo::path(QLibraryInfo::TranslationsPath))) {
        QCoreApplication::installTranslator(t);
        m_qtTranslator = t;
    } else {
        delete t;
    }
}

const NativeLanguage* MainWindow::dialogLanguage()
{
    if (m_nativeLang.isLoaded())
        return &m_nativeLang;
    if (!m_englishLang.isLoaded())
        m_englishLang.loadFile(pathAppend(localizationDir(), "english.xml"), true);
    return &m_englishLang;
}

// Re-applies config.xml settings to the running UI (upstream applies each preference change at once)
void MainWindow::applySettings()
{
    const GuiConfig& g = m_config.gui;
    for (EditorPane* p : m_panes) {
        applyEditorSettings(p);
        if (Buffer* b = buffer(p->current()))
            applyLanguageToPane(p, b);
        p->tabBar()->setTabsClosable(g.tabCloseButton);
        p->tabBar()->setMovable(g.tabDragAndDrop);
        p->tabBar()->setVisible(!g.tabHide);
        p->tabBar()->setShape(g.tabVertical ? QTabBar::RoundedWest : QTabBar::RoundedNorth);
    }
    menuBar()->setVisible(g.menuBarShow);
    statusBar()->setVisible(g.statusBarShow);
    if (m_themeApplied) // Preferences > Toolbar changes the settings of the current mode
        syncToolbarToMode(m_themeIsDark);
    buildToolbar();
    if (g.snapshotMode)
        m_backupTimer->start(std::max(1000, g.snapshotBackupTiming));
    else
        m_backupTimer->stop();
    m_files->settings();
    updateRecentMenu();
    for (EditorPane* p : m_panes)
        updateAutoCompletionLanguage(p);
    applyTheme();
    updateTitleAndStatus();
}

// Style / override changes: the global options of the language application, then every view
void MainWindow::applyStylesToEditors()
{
    const GuiConfig& g = m_config.gui;
    m_applyOptions.override = {g.globalOverrideFg, g.globalOverrideBg, g.globalOverrideFont, g.globalOverrideFontSize,
                               g.globalOverrideBold, g.globalOverrideItalic, g.globalOverrideUnderline};
    for (const auto& ls : m_styles.lexers())
        if (!ls.ext.empty())
            if (const auto t = langTypeFromName(ls.name))
                m_langs.addUserExtensions(*t, ls.ext);
    for (EditorPane* p : m_panes) {
        applyIndicatorStyles(p->editor());
        applyRepresentations(p);
        if (Buffer* b = buffer(p->current()))
            applyLanguageToPane(p, b);
    }
    if (m_searchResults)
        m_searchResults->applyStyles(m_langs, m_styles, m_applyOptions);
    panelsOnStylesChanged();
    pluginNotify(NPPN_WORDSTYLESUPDATED);
}

// New shortcuts (Shortcut Mapper): saved to shortcuts.xml and applied to menus, macros and editors
void MainWindow::setShortcuts(const ShortcutsFile& f)
{
    m_shortcuts = f;
    std::error_code ec;
    fs::create_directories(pathFromUtf8(m_paths.userDir()), ec);
    m_shortcuts.save(m_paths.shortcutsXml());
    recordShortcutsXmlHmac(); // written by Notepad++ itself: trusted
    m_actions->applyShortcuts(&m_shortcuts);
    rebuildRunMenu();
    rebuildMacroMenu();
    for (EditorPane* p : m_panes)
        applyScintillaKeys(p->editor());
    if (m_plugins) {
        m_plugins->applyShortcuts(m_shortcuts);
        pluginNotify(NPPN_SHORTCUTREMAPPED);
    }
}

PreferencesDialog* MainWindow::preferencesDialog()
{
    if (!m_prefs) {
        PreferencesDialog::Context ctx;
        ctx.config = &m_config;
        ctx.nativeLang = &m_nativeLang;
        ctx.availableLanguages = [this] {
            std::vector<std::pair<std::string, std::string>> out;
            for (const auto& l : NativeLanguage::availableLanguages(localizationDir()))
                out.emplace_back(l.name, l.fileName);
            return out;
        };
        ctx.currentLanguageFile = [this] { return m_currentLanguageFile; };
        ctx.setLanguageFile = [this](const std::string& f) { setUiLanguage(f); };
        ctx.languageNames = [] {
            std::vector<std::string> out;
            for (int i = 0; i < kLangCount; ++i)
                out.emplace_back(langInfo(static_cast<LangType>(i)).shortName);
            return out;
        };
        ctx.openStyleConfigurator = [this] { m_actions->trigger(IDM_LANGSTYLE_CONFIG_DLG); };
        m_prefs = new PreferencesDialog(ctx, this);
        connect(m_prefs, &PreferencesDialog::settingsChanged, this, &MainWindow::applySettings);
    }
    return m_prefs;
}

void MainWindow::registerSettingsCommands()
{
    ActionRegistry* r = m_actions;
    r->setHandler(IDM_SETTING_PREFERENCE, {[this] {
        PreferencesDialog* d = preferencesDialog();
        d->reload();
        d->show();
        d->raise();
    }});
    r->setHandler(IDM_EDIT_CHANGESEARCHENGINE, {[this] {
        PreferencesDialog* d = preferencesDialog();
        d->reload();
        d->showPage(QStringLiteral("SearchEngine"));
    }});
    r->setHandler(IDM_LANGSTYLE_CONFIG_DLG, {[this] {
        StyleConfigurator::Context ctx;
        ctx.styles = &m_styles;
        ctx.currentThemePath = &m_currentThemePath;
        ctx.gui = &m_config.gui;
        ctx.langs = &m_langs;
        ctx.nativeLang = dialogLanguage();
        ctx.userThemesDir = pathAppend(m_paths.userDir(), "themes");
        ctx.dataThemesDir = pathAppend(m_dataDir, "themes");
        ctx.userStylersXml = m_paths.stylersXml();
        ctx.modelStylersXml = pathAppend(m_dataDir, "stylers.model.xml");
        ctx.apply = [this] { applyStylesToEditors(); };
        auto* dlg = new StyleConfigurator(ctx, this);
        dlg->setAttribute(Qt::WA_DeleteOnClose);
        connect(dlg, &QDialog::accepted, this, [this] {
            // upstream: the theme of the current mode is DarkMode darkThemeName / lightThemeName
            // (file name in themes/, "" = stylers.xml)
            const QFileInfo fi(QString::fromStdString(m_currentThemePath));
            const bool isStylers = fi == QFileInfo(QString::fromStdString(m_paths.stylersXml()))
                                   || fi == QFileInfo(QString::fromStdString(pathAppend(m_dataDir, "stylers.model.xml")));
            const std::string name = isStylers ? std::string() : fi.fileName().toStdString();
            (isDarkMode() ? m_config.gui.darkThemeName : m_config.gui.lightThemeName) = name;
        });
        m_styleConfigurator = dlg;
        dlg->show();
    }});
    r->setHandler(IDM_SETTING_SHORTCUT_MAPPER, {[this] {
        std::vector<ShortcutMapper::PluginCommand> pluginCommands;
        if (m_plugins)
            for (const PluginHost::Command& c : m_plugins->commands())
                pluginCommands.push_back({c.module, c.index, c.plugin + QStringLiteral(" - ") + c.name, c.defaultKey});
        ShortcutMapper dlg(m_shortcuts, m_actions, dialogLanguage(), this, pluginCommands);
        if (dlg.exec() == QDialog::Accepted)
            setShortcuts(dlg.result());
    }});
    r->setHandler(IDM_SETTING_SHORTCUT_MAPPER_MACRO, {[this] { m_actions->trigger(IDM_SETTING_SHORTCUT_MAPPER); }});
    r->setHandler(IDM_SETTING_SHORTCUT_MAPPER_RUN, {[this] { m_actions->trigger(IDM_SETTING_SHORTCUT_MAPPER); }});
    r->setHandler(IDM_SETTING_IMPORTSTYLETHEMES, {[this] {
        const QStringList files = QFileDialog::getOpenFileNames(this, tr("Import style theme(s)"), {}, tr("Style themes (*.xml)"));
        if (files.isEmpty())
            return;
        std::error_code ec;
        const fs::path dir = pathFromUtf8(pathAppend(m_paths.userDir(), "themes"));
        fs::create_directories(dir, ec);
        for (const QString& f : files)
            fs::copy_file(pathFromUtf8(f.toStdString()), dir / pathFromUtf8(QFileInfo(f).fileName().toStdString()),
                          fs::copy_options::overwrite_existing, ec);
        QMessageBox::information(this, QStringLiteral("Notepad++"), tr("%n theme(s) imported.", nullptr, static_cast<int>(files.size())));
    }});
    // upstream addNppPlugins: each plugin goes to plugins/<name>/<name>.dll; loaded at the next start
    // (the plugin host itself arrives in phase 7)
    r->setHandler(IDM_SETTING_IMPORTPLUGIN, {[this] {
#if defined(Q_OS_WIN)
        const QString filter = tr("Notepad++ plugin (*.dll)");
#elif defined(Q_OS_MACOS)
        const QString filter = tr("Notepad++ plugin (*.dylib)");
#else
        const QString filter = tr("Notepad++ plugin (*.so)");
#endif
        const QStringList files = QFileDialog::getOpenFileNames(this, tr("Import plugin(s)"), {}, filter);
        if (importPlugins(files) > 0) {
            const auto t = m_nativeLang.messageBox("NeedToRestartToLoadPlugins",
                                                   "You have to restart Notepad++ to load plugins you installed.",
                                                   "Notepad++ needs to be relaunched");
            QMessageBox::information(this, QString::fromStdString(t.title), QString::fromStdString(t.message));
        }
    }});
    r->setHandler(IDM_SETTING_OPENPLUGINSDIR, {[this] {
        std::error_code ec;
        fs::create_directories(pathFromUtf8(pluginsDir()), ec);
        QDesktopServices::openUrl(QUrl::fromLocalFile(QString::fromStdString(pluginsDir())));
    }});
}

std::string MainWindow::pluginsDir() const
{
    return pathAppend(m_paths.userDir(), "plugins");
}

int MainWindow::importPlugins(const QStringList& files)
{
    int copied = 0;
    std::error_code ec;
    for (const QString& f : files) {
        const QFileInfo fi(f);
        // plugins/<name>/<file>: <name> without the "lib" prefix outside Windows (libtextcase.dylib
        // goes to textcase/, the folder the plugin host and the build output use)
        QString name = fi.completeBaseName();
#if !defined(Q_OS_WIN)
        if (name.startsWith(QLatin1String("lib")) && name.size() > 3)
            name.remove(0, 3);
#endif
        const fs::path dir = pathFromUtf8(pathAppend(pluginsDir(), name.toStdString()));
        fs::create_directories(dir, ec);
        if (fs::copy_file(pathFromUtf8(f.toStdString()), dir / pathFromUtf8(fi.fileName().toStdString()),
                          fs::copy_options::overwrite_existing, ec))
            ++copied;
    }
    return copied;
}

} // namespace npp::ui
