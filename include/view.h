#pragma once

#include <QtWidgets/QMainWindow>
#include <QtWebEngineWidgets/QtWebEngineWidgets>
#include <QSplashScreen>
#include <QBitmap>
#include <QWebChannel>

#include "settings.h"
#include "ui_channel.h"
#include "ui_main_window.h"

class MainWindow : public QMainWindow
{
	Q_OBJECT

public:
	MainWindow(SettingsPtr settings, IUiChannelPtr ui_channel, QWidget* parent = Q_NULLPTR);

	void startWindowDrag();

private:
	SettingsPtr m_settings;
	IUiChannelPtr m_ui_channel;

	Ui::MainWindowClass m_ui;
	QPixmap m_logo;
	QSplashScreen m_splash;
	QWebChannel m_channel;
	QWebEngineView m_web_view;

signals:
	void updateRequested();
};
