#include "FileOpenHandler.h"

#include "MainWindow.h"

#include <QFileOpenEvent>

#include <utility>

namespace npp::ui {

FileOpenHandler::FileOpenHandler(QObject* parent)
    : QObject(parent)
{
}

void FileOpenHandler::setWindow(MainWindow* window)
{
    m_window = window;
    if (!m_pending.isEmpty()) {
        const QStringList files = std::exchange(m_pending, {});
        open(files);
    }
}

bool FileOpenHandler::eventFilter(QObject* watched, QEvent* event)
{
    if (event->type() == QEvent::FileOpen) {
        const auto* e = static_cast<QFileOpenEvent*>(event);
        const QString file = e->file().isEmpty() ? e->url().toLocalFile() : e->file();
        if (!file.isEmpty()) {
            if (m_window)
                open({file});
            else
                m_pending << file;
        }
        return true;
    }
    return QObject::eventFilter(watched, event);
}

void FileOpenHandler::open(const QStringList& files)
{
    CommandLine c;
    c.files = files;
    m_window->openFromCommandLine(c);
    if (m_window->isMinimized())
        m_window->showNormal();
    m_window->raise();
    m_window->activateWindow();
}

} // namespace npp::ui
