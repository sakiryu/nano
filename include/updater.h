#pragma once

#include "settings.h"

#include <expected>
#include <functional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

using FileName = std::string;
using Sha256 = std::string;
using PatchList = std::unordered_map<FileName, Sha256>;
using UpdateList = std::vector<FileName>;

struct ServerPatchList
{
	PatchList patch_list;
	SERIALIZABLE("patches", &ServerPatchList::patch_list);
};

using CheckResult = std::expected<bool, std::string>;
using UpdateResult = std::expected<void, std::string>;
using OnCheckDone = std::function<void(CheckResult)>;
using OnUpdateDone = std::function<void(UpdateResult)>;
using OnUpdateProgress = std::function<void(std::string_view file, int percent, double bytes_per_sec)>;

class Updater
{
public:
	Updater(SettingsPtr settings);
	~Updater();

	void check_for_updates(OnCheckDone on_done = {});
	void begin_update(OnUpdateProgress on_progress = {}, OnUpdateDone on_done = {});

private:
	void compare_files_hash();
	void backup_files(std::vector<std::string> const& files);

	std::unique_ptr<class NetImpl> m_net;
	SettingsPtr m_settings;
	PatchList m_patch_list;
	UpdateList m_update_queue;
};
using UpdaterPtr = std::shared_ptr<Updater>;
