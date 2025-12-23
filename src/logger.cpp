#include "logger.h"

#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/sinks/basic_file_sink.h>

namespace
{
    class SpdLogger : public ILogger
    {
    public:
        explicit SpdLogger(std::string_view name)
        {
            auto console_sink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
            auto file_sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>("nano.log", true);

            m_logger = std::make_shared<spdlog::logger>(std::string(name),
                spdlog::sinks_init_list{ console_sink, file_sink });

            m_logger->set_level(spdlog::level::trace);
            m_logger->set_pattern("[%H:%M:%S] [%^%l%$] %v");
        }

    protected:
        spdlog::logger& get_logger() override { return *m_logger; }

    private:
        std::shared_ptr<spdlog::logger> m_logger;
    };

    ILoggerPtr g_logger;
}

ILoggerPtr create_logger(std::string_view name)
{
    return std::make_shared<SpdLogger>(name);
}

ILogger& log()
{
    if (!g_logger)
    {
        g_logger = create_logger("nano");
    }
    return *g_logger;
}
