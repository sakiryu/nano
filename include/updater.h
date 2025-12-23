#pragma once

#include "settings.h"

#include <expected>
#include <functional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace nano
{
	using FileName = std::string;
	using Sha256 = std::string;
	using PatchList = std::unordered_map<FileName, Sha256>;
	using UpdateList = std::vector<FileName>;

	struct ServerPatchList
	{
		nano::PatchList patch_list;

		JSON_PROPERTIES("patches", &ServerPatchList::patch_list);
	};
}

using CheckResult = std::expected<bool, std::string>;
using UpdateResult = std::expected<void, std::string>;
using OnUpdateProgress = std::function<void(std::string_view file, int percent, double bytes_per_sec)>;

class Updater
{
public:
	Updater(SettingsPtr settings);
	~Updater();

	void check_for_updates(std::function<void(CheckResult)> on_done = {});
	void begin_update(OnUpdateProgress on_progress = {}, std::function<void(UpdateResult)> on_done = {});

private:
	void compare_files_hash();
	void backup_directory(std::vector<std::string> const& files);

	class NetImpl;
	std::unique_ptr<NetImpl> m_net;

	SettingsPtr m_settings;
	nano::PatchList m_patch_list;
	nano::UpdateList m_update_queue;
};
using UpdaterPtr = std::shared_ptr<Updater>;

inline auto create_updater(SettingsPtr settings)
{
	return std::make_shared<Updater>(std::move(settings));
}

