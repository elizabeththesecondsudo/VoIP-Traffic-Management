#include "SessionContext.h"
#include "Translator.h"   

namespace VTM::AudioRelay
{
    SessionContext::SessionContext(
        const std::pair<Config::RulesManager::SourceConfig, Config::RulesManager::SourceConfig>& config,
        boost::asio::io_context& io_context,
        boost::uuids::uuid id)
        : config(config),
        id(id),
        io_context(io_context),
        endpoints(config),
        translator(std::make_shared<AudioTranscoding::Translator>(*this))
    {
    }
}
