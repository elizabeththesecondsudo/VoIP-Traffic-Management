#include <boost/asio/ip/address_v4.hpp>
#include <unordered_set>
#include <sstream>
#include <algorithm>
#include <limits>
#include "RulesValidator.h"

namespace VTM 
{
    namespace Config 
    {
        namespace Validation 
        {

            namespace 
            {
                bool is_valid_ipv4_address(const std::string& ip) 
                {
                    boost::system::error_code error;
                    boost::asio::ip::make_address_v4(ip, error);
                    return !error;
                }

                inline bool is_valid_port(int port) noexcept 
                {
                    return port >= 0 && port <= std::numeric_limits<uint16_t>::max();
                }

                inline void add_or_throw(std::vector<std::string>* errors, const std::string& message) 
                {
                    if (errors) errors->push_back(message);
                    else throw ConfigError(message);
                }

                // --- field helpers ---
                int get_required_int(const PropertyTree& section, const char* key,
                    std::string_view section_name, std::vector<std::string>* errors)
                {
                    auto key_opt = section.get_optional<int>(key);
                    if (!key_opt)
                    {
                        add_or_throw(errors, std::string(section_name) + ": missing integer field '" + key + '\'');
                        return -1;
                    }
                    return *key_opt;
                }

                std::string get_required_str(const PropertyTree& section, const char* key, std::string_view section_name, std::vector<std::string>* errors)
                {
                    auto key_opt = section.get_optional<std::string>(key);
                    if (!key_opt)
                    {
                        add_or_throw(errors, std::string(section_name) + ": missing string field '" + key + '\'');
                        return {};
                    }
                    return *key_opt;
                }

                void validate_ip_field(const PropertyTree& section, const std::string& key, std::string_view section_name, std::vector<std::string>* errors)
                {
                    const auto ip = section.get_optional<std::string>(key);
                    if (!ip || !is_valid_ipv4_address(*ip)) add_or_throw(errors, std::string(section_name) + ": " + key + " is missing or invalid IPv4 address");
                }

                void validate_port_field(const PropertyTree& section, const std::string& key, std::string_view section_name, std::vector<std::string>* errors)
                {
                    const auto port_opt = section.get_optional<int>(key);
                    if (!port_opt || !is_valid_port(*port_opt)) add_or_throw(errors, std::string(section_name) + ": " + key + " is missing or invalid port (0-65535)");
                }

                void validate_positive_int(const PropertyTree& section, const std::string& key, std::string_view section_name, std::vector<std::string>* errors)
                {
                    const auto v = section.get_optional<int>(key);
                    if (!v || *v <= 0) add_or_throw(errors, std::string(section_name) + ": " + key + " must be a positive integer");
                }

                void validate_codec(std::string_view section_name, const PropertyTree& section, const std::string& suffix, std::vector<std::string>* errors)
                {
                    static const std::unordered_set<std::string> supported { "Speex", "Alaw", "Opus"};
                    const std::string key = "Codec" + suffix;
                    const auto codec_opt = section.get_optional<std::string>(key);
                    if (!codec_opt) add_or_throw(errors, std::string(section_name) + ": " + key + " is missing");
                    else if (!supported.count(*codec_opt)) add_or_throw(errors, std::string(section_name) + ": unsupported codec '" + *codec_opt + '\'');
                }
            } 

            /* ---------- one-shot wrappers ---------- */

            void validate_logging_configuration(const PropertyTree& section)
            {
                validate_logging_configuration(section, *static_cast<std::vector<std::string>*>(nullptr));
            }

            void validate_networking(const PropertyTree& section, NetworkingPorts& out_ports) 
            {
                validate_networking(section, out_ports, *static_cast<std::vector<std::string>*>(nullptr));
            }

            void validate_session_configuration(std::string_view section_name, const PropertyTree& section, const NetworkingPorts& listen_ports)
            {
                validate_session_configuration(section_name, section, listen_ports,
                    *static_cast<std::vector<std::string>*>(nullptr));
            }

            /* ---------- bulk implementations ---------- */

            void validate_logging_configuration(const PropertyTree& section, std::vector<std::string>& errors)
            {
                if (!section.get_optional<std::string>("file_path")) add_or_throw(&errors, "[logging] file_path is missing");
                if (!section.get_optional<std::string>("log_filter")) add_or_throw(&errors, "[logging] log_filter is missing");
            }

            void validate_networking(const PropertyTree& section, NetworkingPorts& out_ports, std::vector<std::string>& errors)
            {
                constexpr std::string_view kSec = "[networking]";

                // required fields
                const int rtp = get_required_int(section, "rtp_port", kSec, &errors);
                const int rtcp = get_required_int(section, "rtcp_port", kSec, &errors);
                const int frontend = get_required_int(section, "frontend_port", kSec, &errors);

                // range
                if (!is_valid_port(rtp))  add_or_throw(&errors, "[networking]: rtp_port out of range (0-65535)");
                if (!is_valid_port(rtcp)) add_or_throw(&errors, "[networking]: rtcp_port out of range (0-65535)");
                if (!is_valid_port(frontend))   add_or_throw(&errors, "[networking]: frontend_port out of range (0-65535)");

                // conflicts
                if (rtp == rtcp) add_or_throw(&errors, "[networking]: rtp_port must differ from rtcp_port");
                if (rtp == frontend)   add_or_throw(&errors, "[networking]: rtp_port must differ from frontend_port");
                if (rtcp == frontend)  add_or_throw(&errors, "[networking]: rtcp_port must differ from frontend_port");

                // populate outputs if everything is present
                if (is_valid_port(rtp) && is_valid_port(rtcp) && is_valid_port(frontend))
                {
                    out_ports.rtp_port = static_cast<uint16_t>(rtp);
                    out_ports.rtcp_port = static_cast<uint16_t>(rtcp);
                    out_ports.frontend_port = static_cast<uint16_t>(frontend);
                }
            }

            void validate_session_configuration(std::string_view section_name, const PropertyTree& section, const NetworkingPorts& listen_ports, std::vector<std::string>& errors)
            {
                // A + B symmetrical
                for (char label : {'A', 'B'}) 
                {
                    const std::string sfx = "_" + std::string(1, label);

                    validate_ip_field(section, "IP" + sfx, section_name, &errors);
                    validate_port_field(section, "RTP_Port" + sfx, section_name, &errors);
                    validate_port_field(section, "RTCP_Port" + sfx, section_name, &errors);
                    validate_positive_int(section, "Max_Packet_Size" + sfx, section_name, &errors);
                    validate_codec(section_name, section, sfx, &errors);

                    auto rtp_opt = section.get_optional<int>("RTP_Port" + sfx);
                    auto rtcp_opt = section.get_optional<int>("RTCP_Port" + sfx);
                    if (rtp_opt) 
                    {
                        const uint16_t port = static_cast<uint16_t>(*rtp_opt);
                        if (port == listen_ports.rtp_port)
                            add_or_throw(&errors, std::string(section_name) + ": RTP_Port" + sfx +
                                " equals server listening rtp_port (collision)");
                        if (port == listen_ports.rtcp_port)
                            add_or_throw(&errors, std::string(section_name) + ": RTP_Port" + sfx +
                                " equals server listening rtcp_port (collision)");
                        if (port == listen_ports.frontend_port)
                            add_or_throw(&errors, std::string(section_name) + ": RTP_Port" + sfx +
                                " equals server frontend_port (collision)");
                    }
                    if (rtcp_opt) 
                    {
                        uint16_t port = static_cast<uint16_t>(*rtcp_opt);
                        if (port == listen_ports.rtp_port)
                            add_or_throw(&errors, std::string(section_name) + ": RTCP_Port" + sfx +
                                " equals server listening rtp_port (collision)");
                        if (port == listen_ports.rtcp_port)
                            add_or_throw(&errors, std::string(section_name) + ": RTCP_Port" + sfx +
                                " equals server listening rtcp_port (collision)");
                        if (port == listen_ports.frontend_port)
                            add_or_throw(&errors, std::string(section_name) + ": RTCP_Port" + sfx +
                                " equals server frontend_port (collision)");
                    }
                }

                // cross-side sanity: A and B ports shouldn’t be identical within same session
                auto a_rtp = section.get_optional<int>("RTP_Port_A");
                auto b_rtp = section.get_optional<int>("RTP_Port_B");
                auto a_rtcp = section.get_optional<int>("RTCP_Port_A");
                auto b_rtcp = section.get_optional<int>("RTCP_Port_B");

                if (a_rtp && b_rtp && *a_rtp == *b_rtp) add_or_throw(&errors, std::string(section_name) + ": RTP_Port_A equals RTP_Port_B");
                if (a_rtcp && b_rtcp && *a_rtcp == *b_rtcp) add_or_throw(&errors, std::string(section_name) + ": RTCP_Port_A equals RTCP_Port_B");
            }
        } 
    } 
} 
