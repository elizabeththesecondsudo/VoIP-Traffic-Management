#include <iostream>
#include "AudioListener.h"
#include "AudioSender.h"
#include "FrontendBridge.h"
#include "Translator.h"

int main()
{
    try
    {
        boost::asio::io_context io_context;
        VTM::AudioRelay::AudioListener listener(io_context);
        VTM::AudioRelay::AudioSender sender(io_context);
        sender.set_rtp_sockets(listener.rtp_sockets());
        sender.set_rtcp_sockets(listener.rtcp_sockets());
        VTM::AudioTranscoding::Translator::set_sender(&sender);
        VTM::FrontendComm::FrontendBridge::get_instance();
        io_context.run();
    }
    catch (std::exception& error)
    {
        std::cerr << error.what() << std::endl;
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}

