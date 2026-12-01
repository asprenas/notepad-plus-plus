#pragma once

#include <QObject>
#include <QPointer>
#include <QStringList>

namespace npp::ui {

class MainWindow;

// macOS: files opened from Finder (double click, "Open With"), dropped on the Dock icon or passed
// with `open -a` arrive as QFileOpenEvent on the application, not on the command line. Installed
// on QApplication before the window exists; events that come in before setWindow() are queued.
class FileOpenHandler final : public QObject {
    Q_OBJECT
public:
    explicit FileOpenHandler(QObject* parent = nullptr);
    void setWindow(MainWindow* window); // opens the queued files
    QStringList pending() const { return m_pending; }

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void open(const QStringList& files);
    QPointer<MainWindow> m_window;
    QStringList m_pending;
};

} // namespace npp::ui
