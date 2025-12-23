#include "view.h"
#include <QWebEngineSettings>
#include <QWindow>

namespace
{
	constexpr auto Logo = ":/assets/logo.png";
}

MainWindow::MainWindow(SettingsPtr settings, IUiChannelPtr ui_channel, QWidget* parent)
	: QMainWindow(parent),
	m_settings{ std::move(settings) },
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
	m_web_view.page()->settings()->setAttribute(QWebEngineSettings::JavascriptEnabled, true);
	m_web_view.page()->settings()->setAttribute(QWebEngineSettings::LocalContentCanAccessRemoteUrls, true);
	m_web_view.setContextMenuPolicy(Qt::DefaultContextMenu);
#endif

	m_web_view.load({ "qrc:///assets/index.html" });

	setWindowTitle(m_settings->app_name.c_str());
	setWindowFlags(Qt::FramelessWindowHint);
	setAttribute(Qt::WA_TranslucentBackground, false);

	const auto [width, height] = m_settings->window_dimensions;
	resize(width, height);

	move(screen()->availableGeometry().center() - frameGeometry().center());

	connect(&m_web_view, &QWebEngineView::loadFinished, [this](bool)
		{
			m_splash.hide();
			this->show();

			QTimer::singleShot(500, [this]
			{
				m_ui_channel->set_state("checking");
				emit updateRequested();
			});
		});

}

void MainWindow::startWindowDrag()
{
	if (auto window = windowHandle())
	{
		window->startSystemMove();
	}
}