#pragma once

#include <utility>
#include "RulesConfig.h"
#include <boost/uuid/uuid.hpp>
#include "Endpoints.h"

namespace VTM
{
    namespace AudioTranscoding
    {
        class Translator; 
    }

    namespace AudioRelay
    {
        struct SessionContext
        {
            const std::pair<Config::RulesManager::SourceConfig, Config::RulesManager::SourceConfig> config;
            const boost::uuids::uuid id;
            boost::asio::io_context& io_context;
            const SessionEndpoints endpoints;
            std::shared_ptr<AudioTranscoding::Translator> translator;

            SessionContext(const std::pair<Config::RulesManager::SourceConfig, Config::RulesManager::SourceConfig>& config,
                boost::asio::io_context& io_context, boost::uuids::uuid id);
        };

        enum class SessionPeer
        {
            A,
            B
        };
    }
}