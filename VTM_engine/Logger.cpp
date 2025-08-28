#include <boost/log/core.hpp>
#include <boost/log/sources/severity_logger.hpp>
#include <boost/log/utility/setup/file.hpp>
#include <boost/log/utility/setup/common_attributes.hpp>
#include <boost/log/utility/setup/console.hpp>
#include <boost/log/expressions.hpp>
#include <boost/log/attributes/current_thread_id.hpp>
#include <iostream>
#include "Logger.h"
#include "RulesConfig.h"
#include <boost/log/trivial.hpp>

namespace VTM
{
	namespace Logging
	{
		namespace Logging = boost::log;
		namespace Keywords = boost::log::keywords;

		Logger::Logger()
		{
			Logging::add_console_log
			(
				std::cout,
				Keywords::format = "[%TimeStamp%] [%Severity%] [%ThreadID%]: %Message%"
			);

			Logging::add_file_log
			(
				Keywords::file_name = RulesManager::get_instance().get_value<std::string>("logging.file_path"),
				Keywords::rotation_size = 10 * 1024 * 1024,
				Keywords::format = "[%TimeStamp%] [%Severity%] [%ThreadID%]: %Message%",
				Keywords::auto_flush = true
			);

			set_severity_filter(RulesManager::get_instance().get_value<std::string>("logging.log_filter"));

			Logging::add_common_attributes();

			Logging::core::get()->add_global_attribute("ThreadID", Logging::attributes::current_thread_id());
		}

		Logger& Logger::get_instance()
		{
			static Logger instance;
			return instance;
		}

		void Logger::set_severity_filter(std::string severity_level)
		{
			std::transform(severity_level.begin(), severity_level.end(), severity_level.begin(),
				[](uint8_t c) { return std::tolower(c); });

			Logging::core::get()->set_filter
			(
				Logging::trivial::severity >=
				(
					severity_level == "trace" ? Logging::trivial::trace :
					severity_level == "debug" ? Logging::trivial::debug :
					severity_level == "info" ? Logging::trivial::info :
					severity_level == "warning" ? Logging::trivial::warning :
					severity_level == "error" ? Logging::trivial::error :
					Logging::trivial::fatal
				)
			);
		}

		void Logger::log_trace(std::string_view message)
		{
			BOOST_LOG_TRIVIAL(trace) << message;
		}

		void Logger::log_debug(std::string_view message)
		{
			BOOST_LOG_TRIVIAL(debug) << message;
		}

		void Logger::log_warning(std::string_view message)
		{
			BOOST_LOG_TRIVIAL(warning) << message;
		}

		void Logger::log_info(std::string_view message)
		{
			BOOST_LOG_TRIVIAL(info) << message;
		}

		void Logger::log_error(std::string_view message)
		{
			BOOST_LOG_TRIVIAL(error) << message;
		}

		void Logger::log_fatal(std::string_view message)
		{
			BOOST_LOG_TRIVIAL(fatal) << message;
		}
	}
}
