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
        using SourceConfigPair = std::pair<RulesManager::SourceConfig, RulesManager::SourceConfig>;
        namespace json = boost::json;
        using udp = boost::asio::ip::udp;

        class JsonMessageBuilder
        {
        public:
            static json::object session_init(const SourceConfigPair&, const boost::uuids::uuid&);
            static json::object session_end(const boost::uuids::uuid&);
            static json::object talking(const udp::endpoint&, const boost::uuids::uuid&);
            static json::object disconnected(const udp::endpoint&, const boost::uuids::uuid&);
            static json::object qos_update(const udp::endpoint&, const boost::uuids::uuid&, float, float);

        private:
            static std::stringstream time();
        };
    }
}

#endif // !JSON_MESSAGE_BUILDER_H 
