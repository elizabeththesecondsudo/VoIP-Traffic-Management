#ifndef LOGGER_H
#define LOGGER_H

#include <memory>
#include <spdlog/spdlog.h>

namespace VTM 
{
    namespace Logging 
    {
        class Logger 
        {
        public:
            // === Singleton Access ===
            static Logger& Instance();

            // === Lifecycle ===
            ~Logger() noexcept = default;
            Logger(const Logger&) = delete;
            Logger& operator=(const Logger&) = delete;

            // === Configuration ===
            void SetSeverityFilter(std::string_view severity_level);
            void SetupSinks(const std::string& file_path);
            void Reload();

            // === Logging API ===
            template <typename... Args>
            void LogTrace(spdlog::format_string_t<Args...> fmt, Args&&... args) 
            {
                logger_->trace(fmt, std::forward<Args>(args)...);
            }

            template <typename... Args>
            void LogDebug(spdlog::format_string_t<Args...> fmt, Args&&... args) 
            {
                logger_->debug(fmt, std::forward<Args>(args)...);
            }

            template <typename... Args>
            void LogInfo(spdlog::format_string_t<Args...> fmt, Args&&... args) 
            {
                logger_->info(fmt, std::forward<Args>(args)...);
            }

            template <typename... Args>
            void LogWarning(spdlog::format_string_t<Args...> fmt, Args&&... args) 
            {
                logger_->warn(fmt, std::forward<Args>(args)...);
            }

            template <typename... Args>
            void LogError(spdlog::format_string_t<Args...> fmt, Args&&... args) 
            {
                logger_->error(fmt, std::forward<Args>(args)...);
            }

            template <typename... Args>
            void LogFatal(spdlog::format_string_t<Args...> fmt, Args&&... args) 
            {
                logger_->critical(fmt, std::forward<Args>(args)...);
            }

        private:
            Logger(); 

        private:
            std::string current_file_path_;
            std::string current_severity_;
            std::shared_ptr<spdlog::logger> logger_;
        };
    } 
} 

#define LOG_TRACE(...)   ::VTM::Logging::Logger::Instance().LogTrace(__VA_ARGS__)
#define LOG_DEBUG(...)   ::VTM::Logging::Logger::Instance().LogDebug(__VA_ARGS__)
#define LOG_INFO(...)    ::VTM::Logging::Logger::Instance().LogInfo(__VA_ARGS__)
#define LOG_WARNING(...) ::VTM::Logging::Logger::Instance().LogWarning(__VA_ARGS__)
#define LOG_ERROR(...)   ::VTM::Logging::Logger::Instance().LogError(__VA_ARGS__)
#define LOG_FATAL(...)   ::VTM::Logging::Logger::Instance().LogFatal(__VA_ARGS__)

#endif // LOGGER_H
