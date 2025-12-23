#pragma once
#include <string>
#include <vector>
#include <memory>

#include "data_serializer.h"

struct Settings
{
	std::string app_name;
	std::string target_app;
	std::vector<std::string> target_app_args;
	std::string patch_url;
	std::string pax_file_path;

	struct Size
	{
		int width, height;

		JSON_PROPERTIES(
			"width", &Size::width,
			"height", &Size::height
		);
	} window_dimensions;

	JSON_PROPERTIES(
		"name", &Settings::app_name,
		"size", &Settings::window_dimensions,
		"appToRun", &Settings::target_app,
		"args", &Settings::target_app_args,
		"patchUrl", &Settings::patch_url,
		"paxFile", &Settings::pax_file_path
	);
};
using SettingsPtr = std::shared_ptr<const Settings>;
