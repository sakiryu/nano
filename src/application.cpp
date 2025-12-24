#include "application.h"
#include "json_serializer.h"
#include "pax_vfs.h"
#include "logger.h"
#include "settings.h"
#include "updater.h"
#include "launcher.h"
#include "ui_channel.h"
#include "view.h"
#include "xor_literals.h"

#include <QtWidgets/QApplication>

#include <fstream>

namespace
{
	constexpr auto SettingsFileName = "settings.json";
}

class Application::Impl : public QApplication
{
public:
	Impl(int argc, char** argv) : QApplication{ argc, argv },
		settings{ load_settings() },
		updater{ std::make_shared<Updater>(settings) },
		launcher{ std::make_shared<Launcher>(settings) },
		vfs{ create_vfs(settings) },
		ui_channel{ create_ui_channel() },
		view{ create_view(settings, ui_channel) }
	{
		install_pax_scheme_handler(vfs);
		setup_ui_handlers();
		setup_update_handler();
	}

private:
	SettingsPtr load_settings()
	{
		auto file = std::ifstream{ SettingsFileName };
		if (!file.is_open())
		{
			throw std::runtime_error("Failed to read settings file.");
		}
		
		return std::make_shared<Settings>(
			JsonSerializer::deserialize<Settings>(file)
		);
	}
	
	void setup_ui_handlers()
	{
		auto launch_handler = [this](LaunchResult result) {
			if (!result)
			{
				return log().error("Launch error: {}", result.error());
			}
			
			log().info("Game exited: {}", *result);
			ui_channel->notify_game_exited(*result);
		};

		ui_channel->on_launch([=] { launcher->launch(launch_handler); });
		ui_channel->on_restart([=] { launcher->launch(launch_handler); });
		ui_channel->on_minimize([this] { view->show_minimized(); });
		ui_channel->on_close([this] { view->close(); });
		ui_channel->on_drag_start([this] { view->start_window_drag(); });
	}

	void setup_update_handler()
	{
		view->on_update_requested([this] {
			updater->check_for_updates([this](CheckResult result) {
				if (!result)
				{
					return log().error("Check for updates failed: {}", result.error()),
						ui_channel->set_state("error");
				}

				if (!*result)
				{
					return ui_channel->set_state("ready");
				}

				ui_channel->set_state("updating");
				updater->begin_update(
					[this](std::string_view file, int pct, double bps) {
						ui_channel->send_progress(file, pct, bps);
					},
					[this](UpdateResult result) {
						if (!result)
						{
							return log().error("Update failed: {}", result.error()),
							       ui_channel->set_state("error");
						}
						ui_channel->set_state("ready");
					}
				);
			});
		});
	}

	SettingsPtr settings;
	UpdaterPtr updater;
	LauncherPtr launcher;
	IVfsPtr vfs;
	IUiChannelPtr ui_channel;
	IViewPtr view;
};

Application::Application(int argc, char** argv)
	: m_impl{ std::make_unique<Impl>(argc, argv) }
{
}

Application::~Application() = default;

int Application::main()
{
	return m_impl->exec();
}
