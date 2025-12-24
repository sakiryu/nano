#include "view.h"

#include <QtWidgets/QMainWindow>
#include <QtWebEngineWidgets/QtWebEngineWidgets>
#include <QSplashScreen>
#include <QWebChannel>
#include <QWindow>

#include "ui_main_window.h"

namespace
{
	constexpr auto Logo = ":/assets/logo.png";
}

class MainWindow : public QMainWindow, public IView
{
	Q_OBJECT

public:
	MainWindow(SettingsPtr settings, IUiChannelPtr ui_channel)
		: m_settings{ std::move(settings) },
		m_ui_channel{ std::move(ui_channel) },
		m_logo{ Logo },
		m_splash{ m_logo },
		m_channel{ this },
		m_web_view{ this }
	{
#if defined(_DEBUG)
		qputenv("QTWEBENGINE_REMOTE_DEBUGGING", "7777");
#endif

		m_splash.setMask(m_logo.mask());
		m_splash.show();

		m_ui.setupUi(this);
		m_ui.horizontalLayout->addWidget(&m_web_view);

		auto qobject = static_cast<QObject*>(m_ui_channel->get_qobject());
		m_channel.registerObject("ui", qobject);
		m_web_view.page()->setWebChannel(&m_channel);

#if defined(_DEBUG)
		auto* s = m_web_view.page()->settings();
		s->setAttribute(QWebEngineSettings::JavascriptEnabled, true);
		s->setAttribute(QWebEngineSettings::LocalContentCanAccessRemoteUrls, true);
		m_web_view.setContextMenuPolicy(Qt::DefaultContextMenu);
#endif

		m_web_view.load({ "qrc:///assets/index.html" });

		setWindowTitle(m_settings->app_name.c_str());
		setWindowFlags(Qt::FramelessWindowHint);
		setAttribute(Qt::WA_TranslucentBackground, false);

		const auto [width, height] = m_settings->window_dimensions;
		resize(width, height);

		move(screen()->availableGeometry().center() - frameGeometry().center());

		connect(&m_web_view, &QWebEngineView::loadFinished, [this](bool) {
			m_splash.hide();
			QMainWindow::show();

			QTimer::singleShot(500, [this] {
				m_ui_channel->set_state("checking");
				m_on_update_requested();
			});
		});
	}

	void show_minimized() override { QMainWindow::showMinimized(); }
	void close() override { QMainWindow::close(); }

	void start_window_drag() override { if (auto w = windowHandle()) w->startSystemMove(); }

	void on_update_requested(Action handler) override { m_on_update_requested = std::move(handler); }

private:
	SettingsPtr m_settings;
	IUiChannelPtr m_ui_channel;

	Ui::MainWindowClass m_ui;
	QPixmap m_logo;
	QSplashScreen m_splash;
	QWebChannel m_channel;
	QWebEngineView m_web_view;

	Action m_on_update_requested;
};

IViewPtr create_view(SettingsPtr settings, IUiChannelPtr ui_channel)
{
	return std::make_unique<MainWindow>(std::move(settings), std::move(ui_channel));
}

#include "view.moc"
