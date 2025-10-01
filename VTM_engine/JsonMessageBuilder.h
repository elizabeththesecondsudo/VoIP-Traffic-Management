#ifndef JSON_MESSAGE_BUILDER_H
#define JSON_MESSAGE_BUILDER_H

#include <iostream>
#include <boost/json.hpp>
#include <boost/uuid/uuid.hpp>
#include <boost/asio.hpp>
#include <expected>
#include "RulesConfig.h"
#include "SystemErrors.h"

namespace VTM
{
    namespace FrontendComm
    {
        namespace JsonMessageBuilder
        {
            boost::json::object SessionInit(const std::pair<Config::RulesManager::SourceConfig, Config::RulesManager::SourceConfig>& session_config, boost::uuids::uuid session_id);
            boost::json::object SessionEnd(boost::uuids::uuid session_id);
            boost::json::object Talking(const boost::asio::ip::udp::endpoint& endpoint, boost::uuids::uuid session_id);
            boost::json::object Disconnected(const boost::asio::ip::udp::endpoint& endpoint, boost::uuids::uuid session_id);
            boost::json::object QosUpdate(const boost::asio::ip::udp::endpoint& endpoint, boost::uuids::uuid session_id, float packet_loss, float jitter);
            std::expected<boost::json::object, FrontendError> ParseJsonObject(const std::string& text);
        }
    }
}

#endif // JSON_MESSAGE_BUILDER_H
