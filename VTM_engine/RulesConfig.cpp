#include "RulesConfig.h"
#include "G711Transcoder.h"
#include "SpeexTranscoder.h"
#include <boost/property_tree/ini_parser.hpp>
#include <sstream>
#include "Typedefs.h"

namespace VTM 
{
    namespace Config 
    {
        using ResolvedSession = std::optional<std::pair<RulesManager::SourceConfig, RulesManager::SourceConfig>>;

        RulesManager::RulesManager() 
        {
            boost::property_tree::ini_parser::read_ini("C:/Users/ofek/yd-project/VTM_engine/Rules.ini", rules_tree_);
            validate_configuration_file();
            initialize_codec_config();
        }

        void RulesManager::validate_configuration_file() 
        {
            std::vector<std::string> errors;

            if (auto logging = rules_tree_.get_child_optional("logging")) Validation::validate_logging_configuration(*logging, errors);
            else errors.emplace_back("Missing [logging] section");

            if (auto net = rules_tree_.get_child_optional("networking")) Validation::validate_networking(*net, listen_ports_, errors);
            else errors.emplace_back("Missing [networking] section");

            for (const auto& [name, node] : rules_tree_) 
            {
                if (!std::string_view(name).starts_with("session")) continue;
                Validation::validate_session_configuration(name, node, listen_ports_, errors);
            }

            if (!errors.empty()) 
            {
                std::ostringstream oss;
                oss << "Configuration file contains " << errors.size() << " problem"
                    << (errors.size() == 1 ? "" : "s") << ":\n";
                for (const auto& e : errors) oss << "\t" << e << '\n';
                throw Validation::ConfigError(oss.str());
            }
        }

        RulesManager& RulesManager::get_instance() 
        {
            static RulesManager instance;
            return instance;
        }

        uint16_t RulesManager::get_port(AudioRelay::PacketProtocol protocol) const 
        {
            switch (protocol) 
            {
            case AudioRelay::PacketProtocol::RTP: return listen_ports_.rtp_port;
            case AudioRelay::PacketProtocol::RTCP: return listen_ports_.rtcp_port;
            case AudioRelay::PacketProtocol::WebSocket: return listen_ports_.frontend_port;
            }
            return {}; 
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
            for (const auto& [name, node] : rules_tree_) 
            {
                if (!std::string_view(name).starts_with("session")) continue;

                for (char endpoint_label : {'A', 'B'}) 
                {
                    const std::string suffix = "_" + std::string(1, endpoint_label);
                    if (node.get<std::string>("Codec" + suffix) == codec) return true;
                }
            }

            return false;
        }

        void RulesManager::initialize_codec_config() const 
        {
            if (is_g711_codec_present()) AudioTranscoding::G711Transcoder::initialize_alaw_lookup_tables();
        }

        size_t RulesManager::find_biggest_mtu() const 
        {
            size_t biggest = 0;

            for (const auto& [name, node] : rules_tree_) 
            {
                if (!std::string_view(name).starts_with("session")) continue;

                for (char endpoint_label : {'A', 'B'}) 
                {
                    const std::string suffix = "_" + std::string(1, endpoint_label);
                    const size_t mtu = node.get<size_t>("Max_Packet_Size" + suffix);
                    biggest = std::max(biggest, mtu);
                }
            }
            return biggest;
        }

        ResolvedSession RulesManager::find_session_config(const udp::endpoint& endpoint, AudioRelay::PacketProtocol protocol) const 
        {
            for (const auto& [name, node] : rules_tree_) 
            {
                if (!std::string_view(name).starts_with("session")) continue;

                for (char label : {'A', 'B'}) 
                {
                    const std::string ip_key = "IP_" + std::string(1, label);
                    const std::string port_key = std::string(
                        (protocol == AudioRelay::PacketProtocol::RTP) ? "RTP_Port_" : "RTCP_Port_") + std::string(1, label);
                    const std::string ip = node.get<std::string>(ip_key);
                    const uint16_t port = node.get<uint16_t>(port_key);

                    if (ip == endpoint.address().to_string() && port == endpoint.port())
                    {
                        SourceConfig config_a(node, 'A');
                        SourceConfig config_b(node, 'B');
                        return std::make_pair(std::move(config_a), std::move(config_b));
                    }
                }
            }

            return std::nullopt;
        }
    } 
} 
