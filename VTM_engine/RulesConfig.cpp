#include "RulesConfig.h"
#include "G711Transcoder.h"
#include "SpeexTranscoder.h"
#include <iostream>
#include <boost/property_tree/ini_parser.hpp>

namespace VTM
{
	namespace Config
	{
		RulesManager::RulesManager() :m_validator()
		{
			boost::property_tree::ini_parser::read_ini("C:/Users/ofek/yd-project/test_cmake/Rules.ini", m_rulesTree);
			validate_configuration_file();
			initialize_codec_config();
		}

		void RulesManager::validate_configuration_file()
		{
			if (!m_rulesTree.get_child_optional("logging"))
				throw std::runtime_error("Missing [logging] section");
			m_validator.validate_logging_configuration(m_rulesTree.get_child("logging"));

			if (!m_rulesTree.get_child_optional("frontend_bridge"))
				throw std::runtime_error("Missing [frontend_bridge] section");
			m_validator.validate_frontend_communication(m_rulesTree.get_child("frontend_bridge"));
			const auto& section = m_rulesTree.get_child("frontend_bridge");
			int port = section.get<int>("port");

			for (const auto& section : m_rulesTree)
			{
				if (section.first.find("session") != 0)
					continue;

				m_validator.validate_session_configuration(section.first, section.second, port);
			}
		}

		RulesManager& RulesManager::get_instance()
		{
			static RulesManager instance;
			return instance;
		}

		std::unordered_set<int> RulesManager::get_rtp_streams_ports() const
		{
			return get_ports("Listening_RTP_Port");
		}

		std::unordered_set<int> RulesManager::get_rtcp_streams_ports() const
		{
			return get_ports("Listening_RTCP_Port");
		}

		std::unordered_set<int> RulesManager::get_ports(const std::string& port_key) const
		{
			std::unordered_set<int> ports;
			for (const auto& section : m_rulesTree)
			{
				if (section.first.find("session") == 0)
				{
					const auto& session_node = section.second;
					ports.insert(session_node.get<int>(port_key + "_A"));
					ports.insert(session_node.get<int>(port_key + "_B"));
				}
			}
			return ports;
		}

		bool RulesManager::is_g711_codec_present() const
		{
			return is_codec_present("G711_alaw");
		}

		bool RulesManager::is_speex_codec_present() const
		{
			return is_codec_present("Speex");
		}

		bool RulesManager::is_codec_present(std::string_view codec) const
		{
			for (const auto& section : m_rulesTree)
			{
				if (section.first.find("session") == 0)
				{
					const auto& session_node = section.second;
					for (char endpoint_label : {'A', 'B'})
					{
						std::string suffix = "_" + std::string(1, endpoint_label);
						if (session_node.get<std::string>("Codec" + suffix) == codec)
							return true;
					}
				}
			}
			return false;
		}

		void RulesManager::initialize_codec_config() const
		{
			if (is_g711_codec_present())
			{
				AudioTranscoding::G711Transcoder::initialize_alaw_lookup_tables();
			}
		}

		size_t RulesManager::find_biggest_mtu() const
		{
			size_t biggest_mtu = 0;
			for (const auto& section : m_rulesTree)
			{
				if (section.first.find("session") == 0)
				{
					const auto& session_node = section.second;
					for (char endpoint_label : {'A', 'B'})
					{
						std::string suffix = "_" + std::string(1, endpoint_label);
						size_t mtu = session_node.get<size_t>("Max_Packet_Size" + suffix);
						biggest_mtu = std::max(biggest_mtu, mtu);
					}
				}
			}
			return biggest_mtu;
		}

		RulesManager::ResolvedSession RulesManager::find_session_config(const udp::endpoint& endpoint, bool is_rtp) const
		{
			std::string port_key = is_rtp ? "RTP_Port" : "RTCP_Port";

			for (auto const& section : m_rulesTree)
			{
				if (section.first.find("session") != 0)
					continue;

				auto const& node = section.second;

				for (char label : {'A', 'B'})
				{
					std::string ip_key = "IP_" + std::string(1, label);
					std::string port_key_with_suffix = port_key + "_" + label;

					if (node.get<std::string>(ip_key) == endpoint.address().to_string() &&
						node.get<int>(port_key_with_suffix) == endpoint.port())
					{
						SourceConfig cfgA = build_source_config(node, 'A');
						SourceConfig cfgB = build_source_config(node, 'B');
						return std::make_pair(std::move(cfgA), std::move(cfgB));
					}
				}
			}
			return std::nullopt;
		}

		RulesManager::SourceConfig RulesManager::build_source_config(const property_tree& session_node, char side_label)
		{
			SourceConfig source_config;
			std::string label_str(1, side_label);  

			source_config.ip = session_node.get<std::string>("IP_" + label_str);
			source_config.rtp_port = session_node.get<int>("RTP_Port_" + label_str);
			source_config.rtcp_port = session_node.get<int>("RTCP_Port_" + label_str);
			source_config.expected_rtp_port = session_node.get<int>("Listening_RTP_Port_" + label_str);
			source_config.expected_rtcp_port = session_node.get<int>("Listening_RTCP_Port_" + label_str);
			source_config.codec = session_node.get<std::string>("Codec_" + label_str);
			source_config.max_packet_size = session_node.get<size_t>("Max_Packet_Size_" + label_str);

			return source_config;
		}
	}
}
