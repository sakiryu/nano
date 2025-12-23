#include "launcher.h"

#include <QProcess>
#include <QFileInfo>

namespace
{
    std::string process_error_to_string(QProcess::ProcessError err)
    {
        switch (err)
        {
            case QProcess::FailedToStart: return "Failed to start process";
            case QProcess::Crashed: return "Process crashed";
            case QProcess::Timedout: return "Process timed out";
            case QProcess::WriteError: return "Write error";
            case QProcess::ReadError: return "Read error";
            default: return "Unknown error";
        }
    }
}

class Launcher::Impl
{
public:
    SettingsPtr settings;
    QProcess process;
    QMetaObject::Connection finished_connection;
    QMetaObject::Connection error_connection;
};

Launcher::Launcher(SettingsPtr settings)
    : m_impl{std::make_unique<Impl>()}
{
    m_impl->settings = std::move(settings);
}

Launcher::~Launcher() = default;

void Launcher::launch(std::function<void(LaunchResult)> on_done)
{
    if (m_impl->process.state() != QProcess::NotRunning)
    {
        if (on_done)
        {
            on_done(std::unexpected("Process is already running"));
        }
        return;
    }

    auto exe = QString::fromStdString(m_impl->settings->target_app);
    if (!QFileInfo::exists(exe))
    {
        if (on_done)
        {
            on_done(std::unexpected("Executable not found: " + exe.toStdString()));
        }
        return;
    }

    QStringList args;
    for (auto const& arg : m_impl->settings->target_app_args)
    {
        args << QString::fromStdString(arg);
    }

    QObject::disconnect(m_impl->finished_connection);
    QObject::disconnect(m_impl->error_connection);

    m_impl->finished_connection = QObject::connect(&m_impl->process,
        QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
        [on_done](int code, QProcess::ExitStatus) {
            if (on_done)
            {
                on_done(code);
            }
        });

    m_impl->error_connection = QObject::connect(&m_impl->process,
        &QProcess::errorOccurred,
        [on_done](QProcess::ProcessError err) {
            if (on_done)
            {
                on_done(std::unexpected(process_error_to_string(err)));
            }
        });

    m_impl->process.start(exe, args);
}
