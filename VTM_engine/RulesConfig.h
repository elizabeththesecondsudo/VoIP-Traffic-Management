#ifndef RULES_CONFIG_H
#define RULES_CONFIG_H

#include <boost/asio.hpp>
#include <optional>
#include <functional>
#include "PacketProtocol.h"
#include "RulesValidator.h"
#include "Codec.h"

namespace VTM
{
    namespace Config
    {
        class RulesManager
        {
        public:
            // === Nested Types ===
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

        public:
            // === Singleton Access ===
            static RulesManager& Instance();

        public:
            // === Lifecycle ===
            ~RulesManager() noexcept = default;
            RulesManager(const RulesManager&) = delete;
            RulesManager& operator=(const RulesManager&) = delete;

        public:
            // === Public API ===
            template <typename T>
            T GetValue(const std::string& key) const
            {
                return rules_tree_.get<T>(key);
            }
            uint16_t Port(AudioRelay::PacketProtocol protocol) const;
            size_t FindBiggestMtu() const;
            std::optional<std::pair<SourceConfig, SourceConfig>> FindSessionConfig(const boost::asio::ip::udp::endpoint& endpoint, AudioRelay::PacketProtocol protocol) const;
            bool IsCodecPresent(AudioTranscoding::PayloadType payload_type) const;
            const NetworkingPorts& ListenPorts() const { return listen_ports_; }
            void Reload(const std::string& path = "C:/Users/ofek/yd-project/VTM_engine/Rules.json");

        public:
            // === Events ===
            std::function<void()> on_reload;

        private:
            // === Internal Helpers ===
            RulesManager();
            void LoadFromFile(const std::string& path);
            void InitializeCodecConfig() const;

        private:
            // === Internal State ===
            PropertyTree rules_tree_;
            NetworkingPorts listen_ports_;
        };
    }
}

#endif // RULES_CONFIG_H
