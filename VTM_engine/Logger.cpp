#include "Logger.h"
#include "RulesConfig.h"

#include <spdlog/async.h>
#include <spdlog/sinks/rotating_file_sink.h>
#include <spdlog/sinks/stdout_color_sinks.h>

namespace VTM
{
    namespace Logging 
    {
        Logger::Logger()
            : current_file_path_(Config::RulesManager::Instance().GetValue<std::string>("logging.file_path")),
            current_severity_(Config::RulesManager::Instance().GetValue<std::string>("logging.log_filter"))
        {
            spdlog::init_thread_pool(8192, 1);

            SetupSinks(current_file_path_);
            SetSeverityFilter(current_severity_);
        }

        Logger& Logger::Instance() 
        {
            static Logger instance;
            return instance;
        }

        void Logger::SetupSinks(const std::string& file_path) 
        {
            auto console_sink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
            auto file_sink = std::make_shared<spdlog::sinks::rotating_file_sink_mt>(
                file_path, 10 * 1024 * 1024, 3);

            logger_ = std::make_shared<spdlog::async_logger>(
                "vtm",
                spdlog::sinks_init_list{ console_sink, file_sink },
                spdlog::thread_pool(),
                spdlog::async_overflow_policy::overrun_oldest);

            spdlog::set_default_logger(logger_);
            spdlog::set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%^%l%$] [TID:%t] %v");
            spdlog::flush_on(spdlog::level::warn);
        }

        void Logger::SetSeverityFilter(std::string_view severity_level) 
        {
            namespace LogLevel = spdlog::level;

            if (severity_level == "trace")     logger_->set_level(LogLevel::trace);
            else if (severity_level == "debug") logger_->set_level(LogLevel::debug);
            else if (severity_level == "info")  logger_->set_level(LogLevel::info);
            else if (severity_level == "warning") logger_->set_level(LogLevel::warn);
            else if (severity_level == "error") logger_->set_level(LogLevel::err);
            else                                 logger_->set_level(LogLevel::critical);
        }

        void Logger::Reload() 
        {
            auto& rules = Config::RulesManager::Instance();
            const std::string new_file = rules.GetValue<std::string>("logging.file_path");
            const std::string new_filter = rules.GetValue<std::string>("logging.log_filter");

            if (new_file != current_file_path_) 
            {
                SetupSinks(new_file);
                current_file_path_ = new_file;
            }

            if (new_filter != current_severity_)
            {
                SetSeverityFilter(new_filter);
                current_severity_ = new_filter;
            }

            LogInfo("Logger configuration reloaded.");
        }
    } 
} 
