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
		namespace logging = boost::log;
		namespace keywords = boost::log::keywords;

		Logger::Logger()
		{
			logging::add_console_log
			(
				std::cout,
				keywords::format = "[%TimeStamp%] [%Severity%] [%ThreadID%]: %Message%"
			);

			logging::add_file_log
			(
				keywords::file_name = RulesManager::get_instance().get_value<std::string>("logging.file_path"),
				keywords::rotation_size = 10 * 1024 * 1024,
				keywords::format = "[%TimeStamp%] [%Severity%] [%ThreadID%]: %Message%",
				keywords::auto_flush = true
			);

			std::string severity_level = RulesManager::get_instance().get_value<std::string>("logging.log_filter");
			std::transform(severity_level.begin(), severity_level.end(), severity_level.begin(),
				[](unsigned char c) { return std::tolower(c); });
			set_severity_filter(severity_level);

			logging::add_common_attributes();

			logging::core::get()->add_global_attribute("ThreadID", logging::attributes::current_thread_id());

		}

		Logger& Logger::get_instance()
		{
			static Logger instance;
			return instance;
		}

		void Logger::set_severity_filter(std::string_view severity_level)
		{
			logging::core::get()->set_filter
			(
				logging::trivial::severity >=
				(
					severity_level == "trace" ? logging::trivial::trace :
					severity_level == "debug" ? logging::trivial::debug :
					severity_level == "info" ? logging::trivial::info :
					severity_level == "error" ? logging::trivial::error :
					logging::trivial::fatal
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
