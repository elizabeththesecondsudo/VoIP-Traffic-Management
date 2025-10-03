#include <iostream>
#include <boost/asio.hpp>
#include "SocketRegistry.h"
#include "AudioListener.h"
#include "AudioSender.h"
#include "FrontendBridge.h"
#include "Translator.h"

/*
* TODO for next time:
*   make a struct SessionContext that will contains uuid, endpoints, translator
*   resolve to jitter buffer -> translator problem once and for all
*/

int main()
{
    try
    {
        boost::asio::io_context io_context;

        VTM::AudioRelay::SocketRegistry socket_registry(io_context);
        socket_registry.BuildFromRules();

        VTM::AudioRelay::AudioListener listener(io_context, socket_registry);
        VTM::AudioRelay::AudioSender sender(socket_registry);

        VTM::AudioTranscoding::Translator::SetSender(&sender);

        VTM::FrontendComm::FrontendBridge::Instance();

        auto& rules = VTM::Config::RulesManager::Instance();
        rules.on_reload = [&]() 
        {
            socket_registry.BuildFromRules();
            listener.RebuildReceivers();
        };

        io_context.run();
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << std::endl;
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
