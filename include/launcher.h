#pragma once

#include "settings.h"

#include <expected>
#include <functional>
#include <memory>
#include <string>

using LaunchResult = std::expected<int, std::string>;

class Launcher
{
public:
    explicit Launcher(SettingsPtr settings);
    ~Launcher();

    void launch(std::function<void(LaunchResult)> on_done = {});

private:
    class Impl;
    std::unique_ptr<Impl> m_impl;
};
using LauncherPtr = std::shared_ptr<Launcher>;

inline auto create_launcher(SettingsPtr settings)
{
    return std::make_shared<Launcher>(std::move(settings));
}

