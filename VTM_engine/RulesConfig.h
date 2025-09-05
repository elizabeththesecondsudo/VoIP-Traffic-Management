#ifndef RULES_CONFIG_H
#define RULES_CONFIG_H

#include <boost/property_tree/ptree.hpp>
#include <boost/asio.hpp>
#include <optional>
#include <mutex>
#include <string>
#include "PacketProtocol.h"
#include "RulesValidator.h"
#include "Codec.h"

namespace VTM
{
    namespace Config
    {
        using PropertyTree = boost::property_tree::ptree;

        class RulesManager
        {
        public:
            struct SourceConfig
            {
                std::string ip;
                uint16_t rtp_port = 0;
                uint16_t rtcp_port = 0;
                std::string codec;
                size_t max_packet_size = 0;

                SourceConfig(const PropertyTree& node)
                : ip(node.get<std::string>("ip")),
                  rtp_port(node.get<uint16_t>("rtp_port")),
                  rtcp_port(node.get<uint16_t>("rtcp_port")),
                  codec(node.get<std::string>("codec")),
                  max_packet_size(node.get<size_t>("max_packet_size"))
                {

                }
            };

            ~RulesManager() noexcept = default;
            RulesManager(const RulesManager&) = delete;
            RulesManager& operator=(const RulesManager&) = delete;

            static RulesManager& get_instance();

            template <typename T>
            T get_value(const std::string& key) const
            {
                return rules_tree_.get<T>(key);
            }

            uint16_t get_port(AudioRelay::PacketProtocol protocol) const;
            size_t find_biggest_mtu() const;
            std::optional<std::pair<SourceConfig, SourceConfig>> find_session_config(const boost::asio::ip::udp::endpoint& endpoint, AudioRelay::PacketProtocol protocol) const;
            bool is_codec_present(AudioTranscoding::PayloadType payload_type) const;
            const NetworkingPorts& listen_ports() const { return listen_ports_; }

            void reload(const std::string& path = "C:/Users/ofek/yd-project/VTM_engine/Rules.json");
            std::function<void()> on_reload;

        private:
            RulesManager();
            void load_from_file(const std::string& path);
            void initialize_codec_config() const;

            PropertyTree rules_tree_;
            NetworkingPorts listen_ports_;
        };
    }
}

using namespace VTM::Config;

#endif
