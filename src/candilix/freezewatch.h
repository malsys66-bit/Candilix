#pragma once

#include <QObject>
#include <QString>
#include <atomic>
#include <thread>

namespace candilix {

/// Notices when the window stops responding and writes down where, in
/// "freeze.txt" in the settings folder. Nothing is sent anywhere.
class FreezeWatch : public QObject {
    Q_OBJECT
  public:
    explicit FreezeWatch(const QString& settingsPath);
    ~FreezeWatch() override;

  private:
    void run();
    QString mainThreadStack() const;

    const QString m_file;
    std::atomic<bool> m_alive{true};
    std::atomic<bool> m_quit{false};
    void* m_pMainThread{nullptr};
    std::thread m_thread;
};

} // namespace candilix
