#include "RulesConfig.h"
#include "AlawTranscoder.h"
#include "UlawTranscoder.h"
#include <boost/property_tree/json_parser.hpp>
#include <sstream>
#include "Typedefs.h"
#include "Logger.h"

namespace VTM
{
    namespace Config
    {
        using ResolvedSession = std::optional<std::pair<RulesManager::SourceConfig, RulesManager::SourceConfig>>;

        RulesManager::RulesManager()
        {
            LoadFromFile("C:/Users/ofek/yd-project/VTM_engine/Rules.json");
        }

        RulesManager& RulesManager::Instance()
        {
            static RulesManager instance;
            return instance;
        }

        uint16_t RulesManager::Port(AudioRelay::PacketProtocol protocol) const
        {
            switch (protocol)
            {
            case AudioRelay::PacketProtocol::Rtp: return listen_ports_.rtp_port;
            case AudioRelay::PacketProtocol::Rtcp: return listen_ports_.rtcp_port;
            case AudioRelay::PacketProtocol::WebSocket: return listen_ports_.frontend_port;
            default: throw std::invalid_argument("Bad protocol");
            }
        }

        size_t RulesManager::FindBiggestMtu() const
        {
            size_t biggest = 0;

            if (auto sessions = rules_tree_.get_child_optional("sessions"))
            {
                for (const auto& [name, node] : *sessions)
                {
                    const auto& sourceA = node.get_child("sourceA");
                    const auto& sourceB = node.get_child("sourceB");

                    biggest = std::max(biggest, sourceA.get<size_t>("max_packet_size"));
                    biggest = std::max(biggest, sourceB.get<size_t>("max_packet_size"));
                }
            }

            return biggest;
        }

        ResolvedSession RulesManager::FindSessionConfig(const udp::endpoint& endpoint, AudioRelay::PacketProtocol protocol) const
        {
            if (auto sessions = rules_tree_.get_child_optional("sessions"))
            {
                for (const auto& [name, node] : *sessions)
                {
                    for (auto label : { "sourceA", "sourceB" })
                    {
                        const auto& src = node.get_child(label);
                        const std::string ip = src.get<std::string>("ip");
                        const uint16_t port = (protocol == AudioRelay::PacketProtocol::Rtp)
                            ? src.get<uint16_t>("rtp_port")
                            : src.get<uint16_t>("rtcp_port");

                        if (ip == endpoint.address().to_string() && port == endpoint.port())
                        {
                            SourceConfig config_a(node.get_child("sourceA"));
                            SourceConfig config_b(node.get_child("sourceB"));
                            return std::make_pair(std::move(config_a), std::move(config_b));
                        }
                    }
                }
            }

            return std::nullopt;
        }

        bool RulesManager::IsCodecPresent(AudioTranscoding::PayloadType payload_type) const
        {
            std::string_view codec = AudioTranscoding::GetCodecInfo(payload_type).name;

            if (auto sessions = rules_tree_.get_child_optional("sessions"))
            {
                for (const auto& [name, node] : *sessions)
                {
                    const auto& sourceA = node.get_child("sourceA");
                    const auto& sourceB = node.get_child("sourceB");

                    if (sourceA.get<std::string>("codec") == codec || sourceB.get<std::string>("codec") == codec)
                    {
                        return true;
                    }
                }
            }

            return false;
        }

        void RulesManager::Reload(const std::string& path)
        {
            LoadFromFile(path);

            auto& logger = Logging::Logger::Instance();
            logger.Reload();

            if (on_reload)
            {
                on_reload();
            }
        }

        void RulesManager::LoadFromFile(const std::string& path)
        {
            PropertyTree new_tree;
            boost::property_tree::read_json(path, new_tree);

            RulesValidator validator(new_tree, false);
            validator.ValidateAll();

            if (!validator.Errors().empty())
            {
                std::ostringstream oss;
                oss << "Configuration file contains " << validator.Errors().size()
                    << " problem" << (validator.Errors().size() == 1 ? "" : "s") << ":\n";
                for (const auto& e : validator.Errors())
                    oss << "\t" << e << '\n';
                throw VTM::Config::ConfigError(oss.str());
            }

            rules_tree_ = std::move(new_tree);
            listen_ports_ = validator.Ports();

            InitializeCodecConfig();
        }

        void RulesManager::InitializeCodecConfig() const
        {
            using namespace AudioTranscoding;
            
            if (IsCodecPresent(PayloadType::Alaw))
            {
                AlawTranscoder::InitializeLookupTables();
            }

            if (IsCodecPresent(PayloadType::Ulaw))
            {
                UlawTranscoder::InitializeLookupTables();
            }
        }
    }
}
