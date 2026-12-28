#include "candilix/freezewatch.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QTimer>
#include <chrono>

#ifdef _WIN32
#include <windows.h>
#endif

#include "defs_urls.h"
#include "moc_freezewatch.cpp"

namespace candilix {

namespace {
constexpr int kFrozenSeconds = 6;
constexpr qint64 kMaxFileSize = 200000;

void append(const QString& path, const QString& text) {
    QFile file(path);
    const bool tooBig = file.size() > kMaxFileSize;
    if (file.open(tooBig ? QIODevice::WriteOnly : QIODevice::Append)) {
        file.write(text.toUtf8());
    }
}
} // namespace

FreezeWatch::FreezeWatch(const QString& settingsPath)
        : m_file(QDir(settingsPath).filePath(QStringLiteral("freeze.txt"))) {
#ifdef _WIN32
    HANDLE handle = nullptr;
    DuplicateHandle(GetCurrentProcess(),
            GetCurrentThread(),
            GetCurrentProcess(),
            &handle,
            THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION,
            FALSE,
            0);
    m_pMainThread = handle;
#endif
    auto* pTimer = new QTimer(this);
    connect(pTimer, &QTimer::timeout, this, [this] { m_alive = true; });
    pTimer->start(500);
    // Lets the start check on Windows see that reports work
    const int test = qEnvironmentVariableIntValue("CANDILIX_TEST_FREEZE");
    if (test > 0) {
        QTimer::singleShot(20000, this, [test] {
            std::this_thread::sleep_for(std::chrono::seconds(test));
        });
    }
    m_thread = std::thread([this] { run(); });
}

FreezeWatch::~FreezeWatch() {
    m_quit = true;
    m_thread.join();
#ifdef _WIN32
    if (m_pMainThread) {
        CloseHandle(m_pMainThread);
    }
#endif
}

void FreezeWatch::run() {
    int seconds = 0;
    while (!m_quit) {
        for (int i = 0; i < 10 && !m_quit; ++i) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        if (m_alive.exchange(false)) {
            if (seconds >= kFrozenSeconds) {
                append(m_file, QStringLiteral("Responding again after about %1 s\n\n").arg(seconds));
            }
            seconds = 0;
            continue;
        }
        ++seconds;
        // Look again later: a long job moves on, a real hang does not
        if (seconds == kFrozenSeconds || seconds == 20 || seconds == 60) {
            append(m_file,
                    QStringLiteral("%1  Candilix DJ " CANDILIX_VERSION
                                   " has not responded for %2 s\n%3")
                            .arg(QDateTime::currentDateTime().toString(Qt::ISODate),
                                    QString::number(seconds),
                                    mainThreadStack()));
        }
    }
}

QString FreezeWatch::mainThreadStack() const {
    QString text;
#if defined(_WIN32) && defined(_M_X64)
    constexpr int kMaxFrames = 80;
    DWORD64 frames[kMaxFrames];
    int count = 0;
    if (!m_pMainThread || SuspendThread(m_pMainThread) == static_cast<DWORD>(-1)) {
        return text;
    }
    // Nothing in here may allocate memory: the stopped thread may hold the lock
    CONTEXT context = {};
    context.ContextFlags = CONTEXT_FULL;
    if (GetThreadContext(m_pMainThread, &context)) {
        while (count < kMaxFrames && context.Rip) {
            frames[count++] = context.Rip;
            DWORD64 imageBase = 0;
            auto* pFunction = RtlLookupFunctionEntry(context.Rip, &imageBase, nullptr);
            if (pFunction) {
                void* pHandlerData = nullptr;
                DWORD64 establisher = 0;
                RtlVirtualUnwind(UNW_FLAG_NHANDLER,
                        imageBase,
                        context.Rip,
                        pFunction,
                        &context,
                        &pHandlerData,
                        &establisher,
                        nullptr);
            } else {
                // A function without its own stack frame
                DWORD64 address = 0;
                SIZE_T size = 0;
                if (!ReadProcessMemory(GetCurrentProcess(),
                            reinterpret_cast<void*>(context.Rsp),
                            &address,
                            sizeof(address),
                            &size) ||
                        size != sizeof(address)) {
                    break;
                }
                context.Rip = address;
                context.Rsp += 8;
            }
        }
    }
    ResumeThread(m_pMainThread);
    for (int i = 0; i < count; ++i) {
        HMODULE module = nullptr;
        wchar_t name[MAX_PATH] = L"?";
        if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                            GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                    reinterpret_cast<LPCWSTR>(frames[i]),
                    &module)) {
            GetModuleFileNameW(module, name, MAX_PATH);
        }
        text += QStringLiteral("  %1+0x%2\n")
                        .arg(QString::fromWCharArray(name).section(QLatin1Char('\\'), -1),
                                QString::number(frames[i] - reinterpret_cast<DWORD64>(module), 16));
    }
#endif
    return text;
}

} // namespace candilix
