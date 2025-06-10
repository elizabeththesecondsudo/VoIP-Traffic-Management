#ifndef RULES_CONFIG_H
#define RULES_CONFIG_H
#include <boost/property_tree/ptree.hpp>
#include <string>
#include <boost/asio.hpp>
#include <optional>
#include <functional>
#include "RulesValidator.h"

namespace VTM
{
	namespace Config
	{
		using namespace boost::asio::ip;

		class RulesManager
		{
		public:
			struct SourceConfig
			{
				std::string ip = "";
				int rtp_port = 0, rtcp_port = 0;
				int expected_rtp_port = 0;
				int expected_rtcp_port = 0;
				std::string codec = "";
				size_t max_packet_size = 0;
			};

			using ResolvedSession = std::optional<std::pair<SourceConfig, SourceConfig>>;

			RulesManager(const RulesManager&) = delete;
			RulesManager& operator=(const RulesManager&) = delete;

			static RulesManager& get_instance();
			template <typename T>
			T get_value(const std::string& key) const
			{
				return m_rulesTree.get<T>(key);
			}
			std::unordered_set<int> get_rtp_streams_ports() const;
			std::unordered_set<int> get_rtcp_streams_ports() const;
			bool is_g711_codec_present() const;
			bool is_speex_codec_present() const;
			size_t find_biggest_mtu() const;
			ResolvedSession find_session_config(const udp::endpoint&, bool) const;

		private:
			RulesManager();
			void validate_configuration_file();
			static SourceConfig build_source_config(const property_tree&, char);
			std::unordered_set<int> get_ports(const std::string&) const;
			void initialize_codec_config() const;
			bool is_codec_present(std::string_view) const;

			property_tree m_rulesTree;
			RulesValidator m_validator;
		};
	}
}

using namespace VTM::Config;

#endif // !RULES_CONFIG_H
