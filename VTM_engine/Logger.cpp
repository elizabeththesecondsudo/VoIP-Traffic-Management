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
			auto& rules = Config::RulesManager::instance();
			current_file_path_ = rules.get_value<std::string>("logging.file_path");
			current_severity_ = rules.get_value<std::string>("logging.log_filter");

			setup_sinks(current_file_path_);
			set_severity_filter(current_severity_);

			logging::add_common_attributes();
			logging::core::get()->add_global_attribute("ThreadID", logging::attributes::current_thread_id());
		}

		Logger& Logger::instance()
		{
			static Logger instance;
			return instance;
		}

		void Logger::set_severity_filter(const std::string& severity_level)
		{
			std::string lowered = severity_level;
			std::transform(lowered.begin(), lowered.end(), lowered.begin(), ::tolower);

			logging::core::get()->set_filter
			(
				logging::trivial::severity >=
				(
					severity_level == "trace" ? logging::trivial::trace :
					severity_level == "debug" ? logging::trivial::debug :
					severity_level == "info" ? logging::trivial::info :
					severity_level == "warning" ? logging::trivial::warning :
					severity_level == "error" ? logging::trivial::error :
					logging::trivial::fatal
				)
			);
		}

		void Logger::setup_sinks(const std::string& file_path)
		{
			logging::core::get()->remove_all_sinks();

			logging::add_console_log
			(
				std::cout,
				keywords::format = "[%TimeStamp%] [%Severity%] [%ThreadID%]: %Message%"
			);

			logging::add_file_log
			(
				keywords::file_name = file_path,
				keywords::rotation_size = 10 * 1024 * 1024,
				keywords::format = "[%TimeStamp%] [%Severity%] [%ThreadID%]: %Message%",
				keywords::auto_flush = true
			);
		}

		void Logger::reload_from_rules()
		{
			auto& rules = Config::RulesManager::instance();
			const auto new_file = rules.get_value<std::string>("logging.file_path");
			const auto new_filter = rules.get_value<std::string>("logging.log_filter");

			const bool file_changed = (new_file != current_file_path_);
			const bool filter_changed = (new_filter != current_severity_);

			if (file_changed)
			{
				setup_sinks(new_file);
				current_file_path_ = new_file;
			}

			if (filter_changed)
			{
				set_severity_filter(new_filter);
				current_severity_ = new_filter;
			}

			if (file_changed || filter_changed)
			{
				LOG_INFO("Logger configuration reloaded: file=" + current_file_path_ + ", severity=" + current_severity_);
			}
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
