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
			auto& rules = Config::RulesManager::Instance();
			current_file_path_ = rules.GetValue<std::string>("logging.file_path");
			current_severity_ = rules.GetValue<std::string>("logging.log_filter");

			SetupSinks(current_file_path_);
			SetSeverityFilter(current_severity_);

			logging::add_common_attributes();
			logging::core::get()->add_global_attribute("ThreadID", logging::attributes::current_thread_id());
		}

		Logger& Logger::Instance()
		{
			static Logger instance;
			return instance;
		}

		void Logger::SetSeverityFilter(std::string_view severity_level)
		{
			std::string lowered(severity_level);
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

		void Logger::SetupSinks(const std::string& file_path)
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

		void Logger::Reload()
		{
			auto& rules = Config::RulesManager::Instance();
			const auto new_file = rules.GetValue<std::string>("logging.file_path");
			const auto new_filter = rules.GetValue<std::string>("logging.log_filter");

			const bool file_changed = (new_file != current_file_path_);
			const bool filter_changed = (new_filter != current_severity_);

			if (file_changed)
			{
				SetupSinks(new_file);
				current_file_path_ = new_file;
			}

			if (filter_changed)
			{
				SetSeverityFilter(new_filter);
				current_severity_ = new_filter;
			}

			if (file_changed || filter_changed)
			{
				LOG_INFO("Logger configuration reloaded: file=" + current_file_path_ + ", severity=" + current_severity_);
			}
		}

		void Logger::LogTrace(std::string_view message)
		{
			BOOST_LOG_TRIVIAL(trace) << message;
		}

		void Logger::LogDebug(std::string_view message)
		{
			BOOST_LOG_TRIVIAL(debug) << message;
		}

		void Logger::LogInfo(std::string_view message)
		{
			BOOST_LOG_TRIVIAL(info) << message;
		}

		void Logger::LogWarning(std::string_view message)
		{
			BOOST_LOG_TRIVIAL(warning) << message;
		}

		void Logger::LogError(std::string_view message)
		{
			BOOST_LOG_TRIVIAL(error) << message;
		}

		void Logger::LogFatal(std::string_view message)
		{
			BOOST_LOG_TRIVIAL(fatal) << message;
		}
	}
}
