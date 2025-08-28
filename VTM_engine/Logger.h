#ifndef LOGGER_H
#define LOGGER_H

#include <string_view>
#include <string>

namespace VTM
{
	namespace Logging
	{
		class Logger
		{
		public:
			Logger(const Logger& other) = delete;
			Logger& operator=(const Logger& other) = delete;

			static Logger& get_instance();

			void set_severity_filter(std::string severity_level);

			void log_trace(std::string_view message);
			void log_debug(std::string_view message);
			void log_info(std::string_view message);
			void log_warning(std::string_view message);
			void log_error(std::string_view message);
			void log_fatal(std::string_view message);

		private:
			Logger();
			~Logger() = default;
		};
	}
}

#define LOG_TRACE(msg)   VTM::Logging::Logger::get_instance().log_trace(msg)
#define LOG_DEBUG(msg)   VTM::Logging::Logger::get_instance().log_debug(msg)
#define LOG_INFO(msg)    VTM::Logging::Logger::get_instance().log_info(msg)
#define LOG_WARNING(msg) VTM::Logging::Logger::get_instance().log_warning(msg)
#define LOG_ERROR(msg)   VTM::Logging::Logger::get_instance().log_error(msg)
#define LOG_FATAL(msg)   VTM::Logging::Logger::get_instance().log_fatal(msg)

#endif // !LOGGER_H
