#ifndef JSON_MESSAGE_BUILDER_H 
#define JSON_MESSAGE_BUILDER_H

#include <iostream>
#include <boost/json.hpp>
#include "RulesConfig.h"
#include <boost/uuid/uuid.hpp>
#include <boost/asio.hpp>
#include <expected>

namespace VTM
{
    namespace FrontendComm
    {
        namespace JsonMessageBuilder
        {
            boost::json::object session_init(const std::pair<Config::RulesManager::SourceConfig, Config::RulesManager::SourceConfig>& session_config, boost::uuids::uuid session_id);
            boost::json::object session_end(boost::uuids::uuid session_id);
            boost::json::object talking(const boost::asio::ip::udp::endpoint& endpoint, boost::uuids::uuid session_id);
            boost::json::object disconnected(const boost::asio::ip::udp::endpoint& endpoint, boost::uuids::uuid session_id);
            boost::json::object qos_update(const boost::asio::ip::udp::endpoint& endpoint, boost::uuids::uuid session_id, float packet_loss, float jitter);
            std::expected<boost::json::object, std::string> parse_json_object(const std::string& text);
        };
    }
}

#endif // !JSON_MESSAGE_BUILDER_H 
