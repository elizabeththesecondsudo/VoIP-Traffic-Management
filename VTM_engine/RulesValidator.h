#ifndef CONFIG_VALIDATOR_H
#define CONFIG_VALIDATOR_H

#include <boost/property_tree/ptree.hpp>
#include <string>
#include <string_view>
#include <vector>
#include <stdexcept>
#include <cstdint>

namespace VTM
{
    namespace Config
    {
        using PropertyTree = boost::property_tree::ptree;

        struct NetworkingPorts
        {
            uint16_t rtp_port = 0;
            uint16_t rtcp_port = 0;
            uint16_t frontend_port = 0;
        };

        struct ConfigError : std::runtime_error
        {
            using std::runtime_error::runtime_error;
        };

        class RulesValidator
        {
        public:
            RulesValidator(const PropertyTree& tree, bool strict_mode = false);
            ~RulesValidator() noexcept = default;
            void validate_all();
            const std::vector<std::string>& errors() const { return errors_; }
            const NetworkingPorts& ports() const { return ports_; }

        private:
            void validate_logging();
            void validate_networking();
            void validate_sessions();
            int get_required_int(const PropertyTree& section, const char* key, std::string_view section_name);
            std::string get_required_str(const PropertyTree& section, const char* key, std::string_view section_name);
            void validate_ip_field(const PropertyTree& section, const std::string& key, std::string_view section_name);
            void validate_port_field(const PropertyTree& section, const std::string& key, std::string_view section_name);
            void validate_positive_int(const PropertyTree& section, const std::string& key, std::string_view section_name);
            void validate_codec(std::string_view section_name, const PropertyTree& section);
            bool is_local_ipv4(std::string_view ip);
            std::string_view port_name(uint16_t port) const;
            void add_or_throw(const std::string& message);

        private:
            const PropertyTree& tree_;
            NetworkingPorts ports_;
            std::vector<std::string> errors_;
            bool strict_mode_;
        };
    }
}

#endif // CONFIG_VALIDATOR_H
