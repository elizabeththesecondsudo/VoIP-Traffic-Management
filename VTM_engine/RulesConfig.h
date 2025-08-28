#ifndef RULES_CONFIG_H
#define RULES_CONFIG_H

#include <boost/property_tree/ptree.hpp>
#include <string>
#include <boost/asio.hpp>
#include <optional>
#include <unordered_set>
#include "PacketProtocol.h"
#include "RulesValidator.h"   

namespace VTM 
{
    namespace Config 
    {
        class RulesManager 
        {
        public:
            struct SourceConfig
            {
                std::string ip;
                uint16_t rtp_port = 0, rtcp_port = 0;
                std::string codec;
                size_t max_packet_size = 0;

                SourceConfig(const PropertyTree& session_node, char side_label)
                    : ip(session_node.get<std::string>("IP_" + std::string(1, side_label))),
                    rtp_port(session_node.get<uint16_t>("RTP_Port_" + std::string(1, side_label))),
                    rtcp_port(session_node.get<uint16_t>("RTCP_Port_" + std::string(1, side_label))),
                    codec(session_node.get<std::string>("Codec_" + std::string(1, side_label))),
                    max_packet_size(session_node.get<size_t>("Max_Packet_Size_" + std::string(1, side_label)))
                {

                }
            };

            ~RulesManager() noexcept = default;
            RulesManager(const RulesManager& other) = delete;
            RulesManager& operator=(const RulesManager& other) = delete;

            static RulesManager& get_instance();

            template <typename T>
            T get_value(const std::string& key) const { return rules_tree_.get<T>(key); }

            uint16_t get_port(AudioRelay::PacketProtocol protocol) const;
            bool is_g711_codec_present() const;
            bool is_speex_codec_present() const;
            size_t find_biggest_mtu() const;
            std::optional<std::pair<SourceConfig, SourceConfig>> find_session_config(const boost::asio::ip::udp::endpoint& endpoint, AudioRelay::PacketProtocol protocol) const;

            const Validation::NetworkingPorts& listen_ports() const { return listen_ports_; }

        private:
            RulesManager();

            void validate_configuration_file();
            void initialize_codec_config() const;
            bool is_codec_present(std::string_view codec) const;

            PropertyTree rules_tree_;
            Validation::NetworkingPorts listen_ports_{}; 
        };
    }
}

using namespace VTM::Config;

#endif 
