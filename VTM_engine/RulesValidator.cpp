#include "RulesValidator.h"
#include <boost/asio/ip/address_v4.hpp>
#include <unordered_set>
#include <limits>
#include <sstream>
#include <format>
#include "Codec.h"

namespace VTM
{
    namespace Config
    {
        RulesValidator::RulesValidator(const PropertyTree& tree, bool strict_mode)
            : tree_(tree), strict_mode_(strict_mode)
        {
        }

        void RulesValidator::ValidateAll()
        {
            errors_.clear();

            if (tree_.get_child_optional("logging"))
            {
                ValidateLogging();
            }
            else
            {
                AddOrThrow("Missing [logging] section");
            }

            if (tree_.get_child_optional("networking"))
            {
                ValidateNetworking();
            }
            else
            {
                AddOrThrow("Missing [networking] section");
            }

            if (tree_.get_child_optional("sessions"))
            {
                ValidateSessions();
            }
            else
            {
                AddOrThrow("Missing [sessions] section");
            }

            if (strict_mode_ && !errors_.empty())
            {
                std::ostringstream oss;
                oss << "Configuration file contains " << errors_.size()
                    << " problem(s):\n";
                for (const auto& e : errors_)
                {
                    oss << "\t" << e << "\n";
                }
                throw ConfigError(oss.str());
            }
        }

        void RulesValidator::ValidateLogging()
        {
            auto& section = tree_.get_child("logging");

            if (!section.get_optional<std::string>("file_path"))
            {
                AddOrThrow("[logging] file_path is missing");
            }
            if (!section.get_optional<std::string>("log_filter"))
            {
                AddOrThrow("[logging] log_filter is missing");
            }
        }

        void RulesValidator::ValidateNetworking()
        {
            constexpr std::string_view kSec = "[networking]";
            auto& section = tree_.get_child("networking");

            const int rtp = GetRequiredInt(section, "rtp_port", kSec);
            const int rtcp = GetRequiredInt(section, "rtcp_port", kSec);
            const int frontend = GetRequiredInt(section, "frontend_port", kSec);

            auto is_valid_port = [](int port)
                {
                    return port >= 0 && port <= std::numeric_limits<uint16_t>::max();
                };

            if (!is_valid_port(rtp))
            {
                AddOrThrow("[networking]: rtp_port out of range (0-65535)");
            }
            if (!is_valid_port(rtcp))
            {
                AddOrThrow("[networking]: rtcp_port out of range (0-65535)");
            }
            if (!is_valid_port(frontend))
            {
                AddOrThrow("[networking]: frontend_port out of range (0-65535)");
            }

            if (rtp == rtcp)
            {
                AddOrThrow("[networking]: rtp_port must differ from rtcp_port");
            }
            if (rtp == frontend)
            {
                AddOrThrow("[networking]: rtp_port must differ from frontend_port");
            }
            if (rtcp == frontend)
            {
                AddOrThrow("[networking]: rtcp_port must differ from frontend_port");
            }

            if (is_valid_port(rtp) && is_valid_port(rtcp) && is_valid_port(frontend))
            {
                ports_.rtp_port = static_cast<uint16_t>(rtp);
                ports_.rtcp_port = static_cast<uint16_t>(rtcp);
                ports_.frontend_port = static_cast<uint16_t>(frontend);
            }
        }

        void RulesValidator::ValidateSessions()
        {
            const auto& sessions = tree_.get_child("sessions");

            for (const auto& [name, node] : sessions)
            {
                const auto& a = node.get_child("sourceA");
                const auto& b = node.get_child("sourceB");

                for (const auto* label : { "sourceA", "sourceB" })
                {
                    if (!node.get_child_optional(label))
                    {
                        AddOrThrow(std::format("{}: missing section {}", name, label));
                        continue;
                    }

                    const auto& src = node.get_child(label);

                    ValidateIpField(src, "ip", name);
                    ValidatePortField(src, "rtp_port", name);
                    ValidatePortField(src, "rtcp_port", name);
                    ValidatePositiveInt(src, "max_packet_size", name);
                    ValidateCodec(name, src);

                    const std::string ip = src.get<std::string>("ip");
                    const uint16_t rtp_port = src.get<int>("rtp_port");
                    const uint16_t rtcp_port = src.get<int>("rtcp_port");

                    if (IsLocalIpv4(ip))
                    {
                        if (rtp_port == ports_.rtp_port || rtp_port == ports_.rtcp_port || rtp_port == ports_.frontend_port)
                        {
                            AddOrThrow(std::format(
                                "{}: {}.rtp_port points to server's own {} listen port (self-target loop risk)",
                                name, label, PortName(rtp_port)));
                        }

                        if (rtcp_port == ports_.rtp_port || rtcp_port == ports_.rtcp_port || rtcp_port == ports_.frontend_port)
                        {
                            AddOrThrow(std::format(
                                "{}: {}.rtcp_port points to server's own {} listen port (self-target loop risk)",
                                name, label, PortName(rtcp_port)));
                        }
                    }
                }

                const std::string a_ip = a.get<std::string>("ip");
                const std::string b_ip = b.get<std::string>("ip");
                const uint16_t a_rtp = a.get<uint16_t>("rtp_port");
                const uint16_t b_rtp = b.get<uint16_t>("rtp_port");
                const uint16_t a_rtcp = a.get<uint16_t>("rtcp_port");
                const uint16_t b_rtcp = b.get<uint16_t>("rtcp_port");

                if (a_ip == b_ip && a_rtp == b_rtp) 
                {
                    AddOrThrow(std::format("{}: sourceA.rtp_port equals sourceB.rtp_port", name));
                }
                if (a_ip == b_ip && a_rtp == b_rtcp) 
                {
                    AddOrThrow(std::format("{}: sourceA.rtp_port equals sourceB.rtcp_port", name));
                }
                if (a_ip == b_ip && a_rtcp == b_rtcp) 
                {
                    AddOrThrow(std::format("{}: sourceA.rtcp_port equals sourceB.rtcp_port", name));
                }
                if (a_ip == b_ip && a_rtcp == b_rtp) 
                {
                    AddOrThrow(std::format("{}: sourceA.rtcp_port equals sourceB.rtp_port", name));
                }

            }
        }

        int RulesValidator::GetRequiredInt(const PropertyTree& section, const char* key, std::string_view section_name)
        {
            auto key_opt = section.get_optional<int>(key);
            if (!key_opt)
            {
                AddOrThrow(std::format("{}: missing integer field '{}'", section_name, key));
                return -1;
            }
            return *key_opt;
        }

        std::string RulesValidator::GetRequiredString(const PropertyTree& section, const char* key, std::string_view section_name)
        {
            auto key_opt = section.get_optional<std::string>(key);
            if (!key_opt)
            {
                AddOrThrow(std::format("{}: missing string field '{}'", section_name, key));
                return {};
            }
            return *key_opt;
        }

        void RulesValidator::ValidateIpField(const PropertyTree& section, const std::string& key, std::string_view section_name)
        {
            auto is_valid_ipv4 = [](const std::string& ip)
                {
                    boost::system::error_code error;
                    boost::asio::ip::make_address_v4(ip, error);
                    return !error;
                };

            const auto ip = section.get_optional<std::string>(key);
            if (!ip || !is_valid_ipv4(*ip))
            {
                AddOrThrow(std::format("{}: {} is missing or invalid IPv4 address", section_name, key));
            }
        }

        void RulesValidator::ValidatePortField(const PropertyTree& section, const std::string& key, std::string_view section_name)
        {
            const auto port_opt = section.get_optional<int>(key);
            if (!port_opt || *port_opt < 0 || *port_opt > std::numeric_limits<uint16_t>::max())
            {
                AddOrThrow(std::format("{}: {} is missing or invalid port (0-65535)", section_name, key));
            }
        }

        void RulesValidator::ValidatePositiveInt(const PropertyTree& section, const std::string& key, std::string_view section_name)
        {
            const auto v = section.get_optional<int>(key);
            if (!v || *v <= 0)
            {
                AddOrThrow(std::format("{}: {} must be a positive integer", section_name, key));
            }
        }

        void RulesValidator::ValidateCodec(std::string_view section_name, const PropertyTree& section)
        {
            const auto codec_opt = section.get_optional<std::string>("codec");
            if (!codec_opt)
            {
                AddOrThrow(std::format("{}: codec is missing", section_name));
                return;
            }

            if (!AudioTranscoding::IsSupportedCodecName(*codec_opt))
            {
                AddOrThrow(std::format("{}: unsupported codec '{}'", section_name, *codec_opt));
            }
        }

        bool RulesValidator::IsLocalIpv4(std::string_view ip)
        {
            if (ip == "127.0.0.1")
            {
                return true;
            }

            return false;
        }

        std::string_view RulesValidator::PortName(uint16_t port) const
        {
            if (port == ports_.rtp_port) return "RTP";
            if (port == ports_.rtcp_port) return "RTCP";
            if (port == ports_.frontend_port) return "Frontend";
            return "Unknown";
        }

        void RulesValidator::AddOrThrow(const std::string& message)
        {
            if (strict_mode_)
            {
                throw ConfigError(message);
            }
            else
            {
                errors_.push_back(message);
            }
        }
    }
}
