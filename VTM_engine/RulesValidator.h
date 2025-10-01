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
            // === Lifecycle ===
            RulesValidator(const PropertyTree& tree, bool strict_mode = false);
            ~RulesValidator() noexcept = default;

        public:
            // === Public API ===
            void ValidateAll();
            const std::vector<std::string>& Errors() const { return errors_; }
            const NetworkingPorts& Ports() const { return ports_; }

        private:
            // === Validation Sections ===
            void ValidateLogging();
            void ValidateNetworking();
            void ValidateSessions();

        private:
            // === Field Validators ===
            int GetRequiredInt(const PropertyTree& section, const char* key, std::string_view section_name);
            std::string GetRequiredString(const PropertyTree& section, const char* key, std::string_view section_name);
            void ValidateIpField(const PropertyTree& section, const std::string& key, std::string_view section_name);
            void ValidatePortField(const PropertyTree& section, const std::string& key, std::string_view section_name);
            void ValidatePositiveInt(const PropertyTree& section, const std::string& key, std::string_view section_name);
            void ValidateCodec(std::string_view section_name, const PropertyTree& section);

        private:
            // === Internal Helpers ===
            bool IsLocalIpv4(std::string_view ip);
            std::string_view PortName(uint16_t port) const;
            void AddOrThrow(const std::string& message);

        private:
            // === Internal State ===
            const PropertyTree& tree_;
            NetworkingPorts ports_;
            std::vector<std::string> errors_;
            bool strict_mode_ = false;
        };
    }
}

#endif // CONFIG_VALIDATOR_H
