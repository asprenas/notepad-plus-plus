// Platform shell helpers shared by commands and panels (file manager, terminal).
#pragma once

#include <QCoreApplication>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QStandardPaths>
#include <QString>
#include <QStringList>
#include <QTemporaryFile>
#include <QUrl>

namespace npp::ui {

// Shows `path` in the file manager: a folder is opened; a file is selected in its folder on
// Windows (Explorer) and macOS (Finder), its folder is opened elsewhere.
inline void revealInFileManager(const QString& path)
{
    const QFileInfo info(path);
#if defined(Q_OS_WIN)
    if (info.isDir())
        QProcess::startDetached(QStringLiteral("explorer.exe"), {QDir::toNativeSeparators(info.absoluteFilePath())});
    else
        QProcess::startDetached(QStringLiteral("explorer.exe"), {QStringLiteral("/select,") + QDir::toNativeSeparators(path)});
#elif defined(Q_OS_MACOS)
    if (info.isDir())
        QProcess::startDetached(QStringLiteral("open"), {info.absoluteFilePath()});
    else
        QProcess::startDetached(QStringLiteral("open"), {QStringLiteral("-R"), info.absoluteFilePath()});
#else
    QDesktopServices::openUrl(QUrl::fromLocalFile(info.isDir() ? info.absoluteFilePath() : info.absolutePath()));
#endif
}

// Arguments that make terminal emulator `term` run `program` (Linux / BSD).
inline QStringList terminalExecArgs(const QString& term, const QString& program)
{
    const QString base = QFileInfo(term).fileName();
    if (base == QLatin1String("gnome-terminal"))
        return {QStringLiteral("--"), program};
    if (base == QLatin1String("kitty"))
        return {program};
    if (base == QLatin1String("xfce4-terminal"))
        return {QStringLiteral("-x"), program};
    return {QStringLiteral("-e"), program}; // x-terminal-emulator, konsole, alacritty, xterm, $TERMINAL
}

// Shell script that Terminal.app runs for `program` in `dir` (macOS: `open -a Terminal` takes
// no command). It removes itself first; paths are single-quoted, never spliced unquoted.
inline QByteArray terminalCommandScript(const QString& dir, const QString& program)
{
    const auto quoted = [](QString v) { return QStringLiteral("'") + v.replace(QLatin1Char('\''), QStringLiteral("'\\''")) + QStringLiteral("'"); };
    return QStringLiteral("#!/bin/sh\nrm -f -- \"$0\"\ncd -- %1 || exit 1\nexec %2\n").arg(quoted(dir), quoted(program)).toUtf8();
}

// Opens a command prompt / terminal in `dir`; with `program`, runs it there (not on Windows,
// whose PowerShell command starts powershell.exe itself).
inline void openTerminalAt(const QString& dir, const QString& program = {})
{
#if defined(Q_OS_WIN)
    (void)program;
    QProcess::startDetached(QStringLiteral("cmd.exe"), {QStringLiteral("/K"), QStringLiteral("cd /d \"%1\"").arg(QDir::toNativeSeparators(dir))});
#elif defined(Q_OS_MACOS)
    if (program.isEmpty()) {
        QProcess::startDetached(QStringLiteral("open"), {QStringLiteral("-a"), QStringLiteral("Terminal"), dir});
        return;
    }
    QTemporaryFile script(QDir::tempPath() + QStringLiteral("/npp-terminal-XXXXXX.command"));
    script.setAutoRemove(false); // removed by the script itself
    if (!script.open())
        return;
    script.write(terminalCommandScript(dir, program));
    script.close();
    QFile::setPermissions(script.fileName(), QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    QProcess::startDetached(QStringLiteral("open"), {QStringLiteral("-a"), QStringLiteral("Terminal"), script.fileName()});
#else
    QStringList terms;
    if (const QString env = qEnvironmentVariable("TERMINAL"); !env.isEmpty())
        terms << env;
    terms << QStringLiteral("x-terminal-emulator") << QStringLiteral("gnome-terminal") << QStringLiteral("konsole")
          << QStringLiteral("xfce4-terminal") << QStringLiteral("kitty") << QStringLiteral("alacritty") << QStringLiteral("xterm");
    for (const QString& term : terms)
        if (QProcess::startDetached(term, program.isEmpty() ? QStringList() : terminalExecArgs(term, program), dir))
            break;
#endif
}

// pwsh outside Windows: PATH, then the usual install folders (an app started from Finder or a
// desktop launcher has a short PATH without Homebrew's). Empty when not installed.
inline QString powerShellPath()
{
#if defined(Q_OS_WIN)
    return QStringLiteral("powershell.exe");
#else
    static const QString path = [] {
        QString p = QStandardPaths::findExecutable(QStringLiteral("pwsh"));
        if (p.isEmpty())
            p = QStandardPaths::findExecutable(QStringLiteral("pwsh"),
                                               {QStringLiteral("/opt/homebrew/bin"), QStringLiteral("/usr/local/bin"),
                                                QStringLiteral("/usr/local/microsoft/powershell/7"), QStringLiteral("/opt/microsoft/powershell/7"),
                                                QStringLiteral("/snap/bin")});
        return p;
    }();
    return path;
#endif
}

// PowerShell offered: always on Windows, elsewhere only with pwsh installed.
inline bool hasPowerShell()
{
#if defined(Q_OS_WIN)
    return true;
#else
    return !powerShellPath().isEmpty();
#endif
}

// Platform name of the file manager / terminal ("Explorer" / "cmd" upstream).
inline QString fileManagerName()
{
#if defined(Q_OS_WIN)
    return QStringLiteral("Explorer");
#elif defined(Q_OS_MACOS)
    return QStringLiteral("Finder");
#else
    return QCoreApplication::translate("PlatformShell", "File Manager");
#endif
}
inline QString terminalName()
{
#if defined(Q_OS_WIN)
    return QStringLiteral("cmd");
#else
    return QCoreApplication::translate("PlatformShell", "Terminal");
#endif
}

// Replacement text of an Open Containing Folder command (41019 / 41020) outside Windows;
// empty: keep the localized upstream text (always on Windows).
// tabMenu: the long tab context menu form ("Open Containing Folder in ...").
inline QString folderCommandText(int id, bool tabMenu)
{
#if defined(Q_OS_WIN)
    (void)id; (void)tabMenu;
    return {};
#else
    if (id != 41019 && id != 41020)
        return {};
    const QString name = id == 41019 ? fileManagerName() : terminalName();
    return tabMenu ? QCoreApplication::translate("PlatformShell", "Open Containing Folder in %1").arg(name) : name;
#endif
}

} // namespace npp::ui
