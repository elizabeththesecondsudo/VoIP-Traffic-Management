#ifndef RULES_VALIDATION_H
#define RULES_VALIDATION_H

#include <boost/property_tree/ptree.hpp>
#include <string_view>
#include <stdexcept>
#include <cstdint>
#include <vector>
#include <string>

namespace VTM 
{
    namespace Config 
    {
        using PropertyTree = boost::property_tree::ptree;

        namespace Validation 
        {

            struct ConfigError : std::runtime_error 
            {
                using std::runtime_error::runtime_error;
            };

            struct NetworkingPorts 
            {
                uint16_t rtp_port = 0;
                uint16_t rtcp_port = 0;
                uint16_t frontend_port = 0;
            };

            /* ---------- one-shot (throws on first error) ---------- */
            void validate_logging_configuration(const PropertyTree& section);
            void validate_networking(const PropertyTree& section, NetworkingPorts& out_ports);
            void validate_session_configuration(std::string_view section_name, const PropertyTree& section, const NetworkingPorts& listen_ports);

            /* ---------- bulk mode (collect all errors) ------------- */
            void validate_logging_configuration(const PropertyTree& section, std::vector<std::string>& errors);
            void validate_networking(const PropertyTree& section, NetworkingPorts& out_ports, std::vector<std::string>& errors);
            void validate_session_configuration(std::string_view section_name, const PropertyTree& section, const NetworkingPorts& listen_ports, std::vector<std::string>& errors);
        }
    }
}

#endif /* RULES_VALIDATION_H */
