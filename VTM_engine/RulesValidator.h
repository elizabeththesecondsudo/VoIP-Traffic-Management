#ifndef RULES_VALIDATOR_H
#define RULES_VALIDATOR_H
#include <boost/property_tree/ptree.hpp>
#include <string_view>
#include <unordered_set>

namespace VTM
{
	namespace Config
	{
		using property_tree = boost::property_tree::ptree;
		class RulesValidator
		{
		public:
			static constexpr uint16_t MIN_PORT_VALUE = 0;
			static constexpr uint16_t MAX_PORT_VALUE = UINT16_MAX;
			friend class RulesManager;

			RulesValidator() = default;
			~RulesValidator() = default;

		private:
			void validate_logging_configuration(const property_tree&);
			void validate_session_configuration(std::string_view, const property_tree&, int);
			void validate_source_configuration(char, std::string_view, const property_tree&, int);
			void validate_codec(std::string_view, const property_tree&, const std::string&);
			void validate_frontend_communication(const property_tree&);
			bool is_valid_ipv4_address(const std::string&);
			bool is_valid_port(int);
		};
	}
}


#endif // !RULES_VALIDATOR_H
