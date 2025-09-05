#include <iostream>
#include <boost/asio.hpp>
#include "SocketRegistry.h"
#include "AudioListener.h"
#include "AudioSender.h"
#include "FrontendBridge.h"
#include "Translator.h"

int main()
{
    try
    {
        boost::asio::io_context io_context;

        VTM::AudioRelay::SocketRegistry socket_registry(io_context);
        socket_registry.build_from_rules();

        VTM::AudioRelay::AudioListener listener(io_context, socket_registry);
        VTM::AudioRelay::AudioSender sender(socket_registry);

        VTM::AudioTranscoding::Translator::set_sender(&sender);

        VTM::FrontendComm::FrontendBridge::get_instance();

        auto& rules = VTM::Config::RulesManager::get_instance();
        rules.on_reload = [&]() 
        {
            socket_registry.build_from_rules();
            listener.rebuild_receivers();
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
