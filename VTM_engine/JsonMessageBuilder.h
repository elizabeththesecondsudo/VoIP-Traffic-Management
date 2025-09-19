#ifndef JSON_MESSAGE_BUILDER_H 
#define JSON_MESSAGE_BUILDER_H

#include <iostream>
#include <boost/json.hpp>
#include "RulesConfig.h"
#include <boost/uuid/uuid.hpp>
#include <boost/asio.hpp>

namespace VTM
{
    namespace FrontendComm
    {
        class JsonMessageBuilder
        {
        public:
            static boost::json::object session_init(const std::pair<Config::RulesManager::SourceConfig, Config::RulesManager::SourceConfig>& session_config, boost::uuids::uuid session_id);
            static boost::json::object session_end(boost::uuids::uuid session_id);
            static boost::json::object talking(const boost::asio::ip::udp::endpoint& endpoint, boost::uuids::uuid session_id);
            static boost::json::object disconnected(const boost::asio::ip::udp::endpoint& endpoint, boost::uuids::uuid session_id);
            static boost::json::object qos_update(const boost::asio::ip::udp::endpoint& endpoint, boost::uuids::uuid session_id, float packet_loss, float jitter);

        private:
            static std::stringstream time();
        };
    }
}

#endif // !JSON_MESSAGE_BUILDER_H 
