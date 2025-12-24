#pragma once

#include "settings.h"

#include <expected>
#include <functional>
#include <memory>
#include <string>

using LaunchResult = std::expected<int, std::string>;
using OnLaunchDone = std::function<void(LaunchResult)>;

class Launcher
{
public:
    explicit Launcher(SettingsPtr settings);
    ~Launcher();

    void launch(OnLaunchDone on_done = {});

private:
    SettingsPtr m_settings;
    std::unique_ptr<class Impl> m_impl;
};
using LauncherPtr = std::shared_ptr<Launcher>;
