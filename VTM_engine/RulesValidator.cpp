#include "RulesValidator.h"
#include <unordered_set>

namespace VTM
{
	namespace Config
	{
		void RulesValidator::validate_logging_configuration(const property_tree& section)
		{
			if (!section.get_optional<std::string>("file_path"))
				throw std::runtime_error("[logging] file_path is missing");
			if (!section.get_optional<std::string>("log_filter"))
				throw std::runtime_error("[logging] log_filter is missing");
		}

		void RulesValidator::validate_session_configuration(std::string_view section_name, const property_tree& section, int frontend_port)
		{
			for (char endpoint_label : {'A', 'B'})
				validate_source_configuration(endpoint_label, section_name, section, frontend_port);
		}

		void RulesValidator::validate_source_configuration(char endpoint_label, std::string_view section_name, const property_tree& section, int frontend_port)
		{
			std::string suffix = "_" + std::string(1, endpoint_label);

			std::string ip_key = "IP" + suffix;
			if (!section.get_optional<std::string>(ip_key) || !is_valid_ipv4_address(section.get<std::string>(ip_key)))
				throw std::runtime_error(std::string(section_name) + ": " + ip_key + " is missing or invalid");
			std::string rtp_port_key = "RTP_Port" + suffix;
			if (!section.get_optional<int>(rtp_port_key) || !is_valid_port(section.get<int>(rtp_port_key)))
				throw std::runtime_error(std::string(section_name) + ": " + rtp_port_key + " is missing or invalid");
			std::string rtcp_port_key = "RTCP_Port" + suffix;
			if (!section.get_optional<int>(rtcp_port_key) || !is_valid_port(section.get<int>(rtcp_port_key)))
				throw std::runtime_error(std::string(section_name) + ": " + rtcp_port_key + " is missing or invalid");
			std::string listening_rtp_key = "Listening_RTP_Port" + suffix;
			if (section.get_optional<int>(listening_rtp_key))
			{
				int listening_rtp = section.get<int>(listening_rtp_key);
				if (listening_rtp == frontend_port)
					throw std::runtime_error("[frontend_bridge]: port " +
						std::to_string(frontend_port) +
						" conflicts with a listening RTP/RTCP port");
			}
			else
			{
				throw std::runtime_error(std::string(section_name) + ": " + listening_rtp_key + " is missing or invalid");
			}

			std::string listening_rtcp_key = "Listening_RTCP_Port" + suffix;
			if (section.get_optional<int>(listening_rtcp_key))
			{
				int listening_rtcp = section.get<int>(listening_rtcp_key);
				if (listening_rtcp == frontend_port)
					throw std::runtime_error("[frontend_bridge]: port " +
						std::to_string(frontend_port) +
						" conflicts with a listening RTP/RTCP port");
			}
			else
			{
				throw std::runtime_error(std::string(section_name) + ": " + listening_rtcp_key + " is missing or invalid");
			}

			validate_codec(section_name, section, suffix);

			std::string max_packet_size_key = "Max_Packet_Size" + suffix;
			if (!section.get_optional<int>(max_packet_size_key) || section.get<int>(max_packet_size_key) < 0)
			{
				throw std::runtime_error(std::string(section_name) + ": " + max_packet_size_key + " is invalid (not exist or negative)");
			}
		}

		void RulesValidator::validate_codec(std::string_view section_name, const property_tree& section, const std::string& suffix)
		{
			std::unordered_set<std::string> codecs = { "Speex",  "G711_alaw" };
			std::string codec_key = "Codec" + suffix;
			if (!section.get_optional<std::string>(codec_key))
				throw std::runtime_error(std::string(section_name) + ": " + codec_key + " is missing");
			std::string codec = section.get<std::string>(codec_key);
			if (codecs.find(codec) == codecs.end())
				throw std::runtime_error(std::string(section_name) + ": " + codec_key + " contains an unsupported codec: " + codec);
		}

		bool RulesValidator::is_valid_ipv4_address(const std::string& ip)
		{
			size_t start = 0;
			int num, segment_count = 0;
			for (size_t i = 0; i <= ip.size(); i++)
			{
				if (i == ip.size() || ip[i] == '.')
				{
					std::string_view segment(ip.data() + start, i - start);
					start = i + 1;
					segment_count++;
					if (segment.empty() || segment.size() > 3 || !all_of(segment.begin(), segment.end(), ::isdigit))
						return false;
					num = stoi(std::string(segment));
					if (num < 0 || num > 255)
						return false;
				}
			}
			return segment_count == 4;
		}

		bool RulesValidator::is_valid_port(int port)
		{
			return port >= MIN_PORT_VALUE && port <= MAX_PORT_VALUE;
		}

		void RulesValidator::validate_frontend_communication(const property_tree& section)
		{
			int port = section.get<int>("port");
			if (!is_valid_port(port))
				throw std::runtime_error("invalid value for section frontend_bridge");
		}
	}
}
