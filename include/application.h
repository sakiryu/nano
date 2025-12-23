#pragma once

#include <QtWidgets/QApplication>

#include "view.h"
#include "settings.h"
#include "updater.h"
#include "launcher.h"
#include "pax_vfs.h"
#include "ui_channel.h"

class Application
{
	QApplication m_app;
	SettingsPtr m_settings;
	UpdaterPtr m_updater;
	LauncherPtr m_launcher;
	IVfsPtr m_vfs;
	IUiChannelPtr m_ui_channel;
	MainWindow m_view;

	SettingsPtr load_settings();
	IVfsPtr create_vfs();

public:
	Application(int, char**);

	int main();
};
