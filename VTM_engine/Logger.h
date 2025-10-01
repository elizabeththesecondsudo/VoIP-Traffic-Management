#ifndef LOGGER_H
#define LOGGER_H

#include <string_view>
#include <string>
#include <format>

namespace VTM
{
    namespace Logging
    {
        class Logger
        {
        public:
            // === Singleton Access ===
            static Logger& Instance();

        public:
            // === Lifecycle ===
            ~Logger() noexcept = default;
            Logger(const Logger&) = delete;
            Logger& operator=(const Logger&) = delete;

        public:
            // === Configuration ===
            void SetSeverityFilter(std::string_view severity_level);
            void SetupSinks(const std::string& file_path);
            void Reload();

        public:
            // === Logging API ===
            void LogTrace(std::string_view message);
            void LogDebug(std::string_view message);
            void LogInfo(std::string_view message);
            void LogWarning(std::string_view message);
            void LogError(std::string_view message);
            void LogFatal(std::string_view message);

        private:
            // === Construction ===
            Logger();

        private:
            // === Internal State ===
            std::string current_file_path_;
            std::string current_severity_;
        };
    }
}

// === Logging Macros ===
#define LOG_TRACE(msg)   VTM::Logging::Logger::Instance().LogTrace(msg)
#define LOG_DEBUG(msg)   VTM::Logging::Logger::Instance().LogDebug(msg)
#define LOG_INFO(msg)    VTM::Logging::Logger::Instance().LogInfo(msg)
#define LOG_WARNING(msg) VTM::Logging::Logger::Instance().LogWarning(msg)
#define LOG_ERROR(msg)   VTM::Logging::Logger::Instance().LogError(msg)
#define LOG_FATAL(msg)   VTM::Logging::Logger::Instance().LogFatal(msg)

#endif // LOGGER_H
