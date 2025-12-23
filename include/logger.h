#pragma once

#include <spdlog/spdlog.h>
#include <memory>
#include <string>
#include <string_view>

class ILogger
{
public:
    virtual ~ILogger() = default;

    template<typename... Args>
    void trace(spdlog::format_string_t<Args...> fmt, Args&&... args) {
        do_log(spdlog::level::trace, fmt, std::forward<Args>(args)...);
    }

    template<typename... Args>
    void debug(spdlog::format_string_t<Args...> fmt, Args&&... args) {
        do_log(spdlog::level::debug, fmt, std::forward<Args>(args)...);
    }

    template<typename... Args>
    void info(spdlog::format_string_t<Args...> fmt, Args&&... args) {
        do_log(spdlog::level::info, fmt, std::forward<Args>(args)...);
    }

    template<typename... Args>
    void warn(spdlog::format_string_t<Args...> fmt, Args&&... args) {
        do_log(spdlog::level::warn, fmt, std::forward<Args>(args)...);
    }

    template<typename... Args>
    void error(spdlog::format_string_t<Args...> fmt, Args&&... args) {
        do_log(spdlog::level::err, fmt, std::forward<Args>(args)...);
    }

protected:
    virtual spdlog::logger& get_logger() = 0;

private:
    template<typename... Args>
    void do_log(spdlog::level::level_enum lvl, spdlog::format_string_t<Args...> fmt, Args&&... args) {
        get_logger().log(lvl, fmt, std::forward<Args>(args)...);
    }
};
using ILoggerPtr = std::shared_ptr<ILogger>;

ILoggerPtr create_logger(std::string_view name);
ILogger& log();
