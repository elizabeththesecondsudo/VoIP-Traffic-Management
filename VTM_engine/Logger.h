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
			~Logger() noexcept = default;
			Logger(const Logger& other) = delete;
			Logger& operator=(const Logger& other) = delete;
			static Logger& instance();
			void set_severity_filter(const std::string& severity_level);
			void setup_sinks(const std::string& file_path);
			void reload_from_rules();
			void log_trace(std::string_view message);
			void log_debug(std::string_view message);
			void log_info(std::string_view message);
			void log_warning(std::string_view message);
			void log_error(std::string_view message);
			void log_fatal(std::string_view message);

		private:
			Logger();

			std::string current_file_path_;
			std::string current_severity_;
		};
	}
}

#define LOG_TRACE(msg)   VTM::Logging::Logger::instance().log_trace(msg)
#define LOG_DEBUG(msg)   VTM::Logging::Logger::instance().log_debug(msg)
#define LOG_INFO(msg)    VTM::Logging::Logger::instance().log_info(msg)
#define LOG_WARNING(msg) VTM::Logging::Logger::instance().log_warning(msg)
#define LOG_ERROR(msg)   VTM::Logging::Logger::instance().log_error(msg)
#define LOG_FATAL(msg)   VTM::Logging::Logger::instance().log_fatal(msg)

#endif // !LOGGER_H
