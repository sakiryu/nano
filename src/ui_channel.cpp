#include "ui_channel.h"

#include <QObject>
#include <QString>

class UiChannel : public QObject, public IUiChannel
{
    Q_OBJECT

public:
    void on_launch(std::function<void()> handler) override { m_on_launch = std::move(handler); }
    void on_restart(std::function<void()> handler) override { m_on_restart = std::move(handler); }
    void on_minimize(std::function<void()> handler) override { m_on_minimize = std::move(handler); }
    void on_close(std::function<void()> handler) override { m_on_close = std::move(handler); }
    void on_drag_start(std::function<void()> handler) override { m_on_drag_start = std::move(handler); }

    void set_state(std::string_view state) override
    {
        emit stateChanged(QString::fromUtf8(state.data(), state.size()));
    }

    void send_progress(std::string_view file, int pct, double bytes_per_sec) override
    {
        emit updateProgress(
            QString::fromUtf8(file.data(), file.size()),
            pct,
            bytes_per_sec);
    }

    void notify_game_exited(int code) override
    {
        emit gameExited(code);
    }

    void* get_qobject() override
    {
        return static_cast<QObject*>(this);
    }

    Q_INVOKABLE void requestLaunch() { if (m_on_launch) m_on_launch(); }
    Q_INVOKABLE void requestRestart() { if (m_on_restart) m_on_restart(); }
    Q_INVOKABLE void minimizeWindow() { if (m_on_minimize) m_on_minimize(); }
    Q_INVOKABLE void closeWindow() { if (m_on_close) m_on_close(); }
    Q_INVOKABLE void startWindowDrag() { if (m_on_drag_start) m_on_drag_start(); }

signals:
    void stateChanged(QString const& state);
    void updateProgress(QString const& file, int percent, double bytes_per_sec);
    void gameExited(int code);

private:
    std::function<void()> m_on_launch;
    std::function<void()> m_on_restart;
    std::function<void()> m_on_minimize;
    std::function<void()> m_on_close;
    std::function<void()> m_on_drag_start;
};

IUiChannelPtr create_ui_channel()
{
    return std::make_shared<UiChannel>();
}

#include "ui_channel.moc"
