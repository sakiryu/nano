#include "application.h"
#include "data_serializer.h"
#include "pax_vfs.h"
#include "logger.h"
#include "XorString.h"

#include <fstream>

namespace
{
	constexpr auto SettingsFileName = "settings.json";
}

Application::Application(int argc, char** argv) :
	m_app{ argc, argv },
	m_settings{ load_settings() },
	m_updater{ create_updater(m_settings) },
	m_launcher{ create_launcher(m_settings) },
	m_vfs{ create_vfs() },
	m_ui_channel{ create_ui_channel() },
	m_view{ m_settings, m_ui_channel }
{
	if (m_vfs)
	{
		install_pax_scheme_handler(m_vfs);
	}

	m_ui_channel->on_launch([this]() {
		m_launcher->launch([this](LaunchResult result) {
			if (!result)
			{
				log().error("Launch error: {}", result.error());
				return;
			}
			log().info("Game exited: {}", *result);
			m_ui_channel->notify_game_exited(*result);
		});
	});

	m_ui_channel->on_restart([this]() {
		m_launcher->launch([this](LaunchResult result) {
			if (!result)
			{
				log().error("Restart error: {}", result.error());
				return;
			}
			log().info("Game restarted and exited: {}", *result);
			m_ui_channel->notify_game_exited(*result);
		});
	});

	m_ui_channel->on_minimize([this]() { m_view.showMinimized(); });
	m_ui_channel->on_close([this]() { m_view.close(); });
	m_ui_channel->on_drag_start([this]() { m_view.startWindowDrag(); });

	QObject::connect(&m_view, &MainWindow::updateRequested, [this]() {
		m_updater->check_for_updates([this](CheckResult result) {
			if (!result)
			{
				log().error("Check for updates failed: {}", result.error());
				m_ui_channel->set_state("error");
				return;
			}

			if (*result)
			{
				m_ui_channel->set_state("updating");

				m_updater->begin_update(
					[this](std::string_view file, int pct, double bytes_per_sec) {
						m_ui_channel->send_progress(file, pct, bytes_per_sec);
					},
					[this](UpdateResult result) {
						if (!result)
						{
							log().error("Update failed: {}", result.error());
							m_ui_channel->set_state("error");
							return;
						}
						m_ui_channel->set_state("ready");
					}
				);
			}
			else
			{
				m_ui_channel->set_state("ready");
			}
		});
	});
}

SettingsPtr Application::load_settings()
{
	auto file = std::ifstream{ SettingsFileName };
	if (!file.is_open())
	{
		throw std::runtime_error("Failed to read settings file.");
	}

	return std::make_shared<Settings>(
		JsonSerializer::deserialize<Settings>(std::move(file))
	);
}

IVfsPtr Application::create_vfs()
{
	if (m_settings->pax_file_path.empty())
	{
		return nullptr;
	}
	
	auto vfs = std::make_shared<PaxVfs>(XorStr("default-password"));
	vfs->mount(m_settings->pax_file_path);
	return vfs;
}

int Application::main()
{
	return m_app.exec();
}
