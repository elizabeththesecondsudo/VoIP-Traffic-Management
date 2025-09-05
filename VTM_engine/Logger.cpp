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
			auto& rules = VTM::Config::RulesManager::get_instance();
			current_file_path_ = rules.get_value<std::string>("logging.file_path");
			current_severity_ = rules.get_value<std::string>("logging.log_filter");

			setup_sinks(current_file_path_);
			set_severity_filter(current_severity_);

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

		void Logger::reload_from_rules()
		{
			auto& rules = VTM::Config::RulesManager::get_instance();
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

			if (file_changed || filter_changed) LOG_INFO("Logger configuration reloaded: file=" + current_file_path_ + ", severity=" + current_severity_);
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

		void Logger::setup_sinks(const std::string& file_path)
		{
			Logging::core::get()->remove_all_sinks();

			Logging::add_console_log
			(
				std::cout,
				Keywords::format = "[%TimeStamp%] [%Severity%] [%ThreadID%]: %Message%"
			);

			Logging::add_file_log
			(
				Keywords::file_name = file_path,
				Keywords::rotation_size = 10 * 1024 * 1024,
				Keywords::format = "[%TimeStamp%] [%Severity%] [%ThreadID%]: %Message%",
				Keywords::auto_flush = true
			);
		}
	}
}
