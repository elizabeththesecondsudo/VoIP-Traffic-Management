cmake_minimum_required(VERSION 3.10)
project(test_cmake)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED True)

add_compile_options("$<$<C_COMPILER_ID:MSVC>:/utf-8>" "$<$<CXX_COMPILER_ID:MSVC>:/utf-8>")


# Define Boost root directory (where Boost is installed)
set(BOOST_ROOT "C:/local/boost_1_85_0")
set(Boost_NO_SYSTEM_PATHS TRUE)
set(CMAKE_PREFIX_PATH ${BOOST_ROOT})

# Enable static linking
set(Boost_USE_STATIC_LIBS ON)

# Find Boost (only the libraries that need linking)
find_package(Boost 1.85.0 REQUIRED COMPONENTS
    log_setup
    log
    thread
    system
    filesystem
    json
)

set(OPUS_INCLUDE_DIR "C:/Users/ofek/Downloads/opus-1.5.2/opus-1.5.2/include")
set(OPUS_LIB_DIR "C:/Users/ofek/Downloads/opus-1.5.2/opus-1.5.2/build/Release")

set(SPEEX_INCLUDE_DIRS "C:/Users/ofek/Downloads/speex-Speex-1.2.1/speex-Speex-1.2.1/include")
#set(SPEEX_LIBRARIES "C:/Users/ofek/Downloads/speex-Speex-1.2.1/speex-Speex-1.2.1/win32/VS2008/Debug")

link_directories("C:/Users/ofek/Downloads/speex-Speex-1.2.1/speex-Speex-1.2.1/win32/VS2008/x64/Debug")

# Add source to this project's executable
add_executable(test_cmake "main.cpp" "Rtp.h" "Rtp.cpp" "RulesConfig.h" "RulesConfig.cpp" "RtcpCompoundPacket.h" "RtcpCompoundPacket.cpp" "Transcoder.h"  "AlawTranscoder.h" "AlawTranscoder.cpp" "SpeexTranscoder.h" "SpeexTranscoder.cpp"     "JitterBuffer.h" "JitterBuffer.cpp"   "Logger.h" "Logger.cpp" "AudioSource.h" "AudioSource.cpp" "AudioSession.h" "AudioSession.cpp"   "RulesValidator.h" "RulesValidator.cpp" "RtcpPacket.h" "RtcpPacket.cpp"    "RtcpApp.h" "RtcpApp.cpp" "RtcpBye.h" "RtcpBye.cpp"   "RtcpSenderReport.h"  "RtcpReceptionReport.h" "RtcpReceptionReport.cpp" "RtcpSdes.h" "RtcpSdes.cpp"   "RtcpBlockReport.h"   "Translator.h" "Translator.cpp" "SessionManager.h" "SessionManager.cpp" "TimingHistory.h" "TimingHistory.cpp"       "PlcHandler.h" "PlcHandler.cpp"            "RtpUtilities.h" "RtpUtilities.cpp"   "AudioListener.h" "AudioListener.cpp" "AudioSender.h" "AudioSender.cpp"   "FrontendBridge.h" "FrontendBridge.cpp" "JsonMessageBuilder.h" "JsonMessageBuilder.cpp"      "Endpoints.h" "Monitor.h" "Monitor.cpp"  "DelayHistogram.h" "DelayHistogram.cpp" "Utils.h" "RtcpSenderReport.cpp" "Utils.cpp"     "PacketProtocol.h" "SocketRegistry.h" "SocketRegistry.cpp" "Typedefs.h"  "Codec.h" "RtcpBlockReport.cpp" "OpusTranscoder.h" "OpusTranscoder.cpp" "G711Constants.h" "UlawTranscoder.h" "UlawTranscoder.cpp" "Codec.cpp" "CodecFactory.h" "CodecFactory.cpp" "TxStatistics.h" "TxStatistics.cpp" "RtpPacketEditor.h" "RtpPacketEditor.cpp" "RtcpPacketEditor.h" "RtcpPacketEditor.cpp"  "PacketProtocol.cpp" "DelayEstimator.h" "DelayEstimator.cpp"         "SystemErrors.h" "SystemErrors.cpp" "Sessioncontext.h" "Sessioncontext.cpp")

set(SPDLOG_INCLUDE_DIRS "C:/Users/ofek/Downloads/spdlog-1.16.0/spdlog-1.16.0/include")

# Link libraries that require linking
target_link_libraries(test_cmake PRIVATE ${Boost_LIBRARIES} libspeex.lib Boost::log Boost::log_setup Boost::filesystem Boost::thread Boost::system Boost::json opus)

target_link_directories(test_cmake PRIVATE ${OPUS_LIB_DIR})

# Include Boost headers
target_include_directories(test_cmake PRIVATE ${Boost_INCLUDE_DIRS} ${SPEEX_INCLUDE_DIRS} ${OPUS_INCLUDE_DIR} ${SPDLOG_INCLUDE_DIRS})

configure_file(${CMAKE_SOURCE_DIR}/Rules.json ${CMAKE_BINARY_DIR}/Rules.ini COPYONLY)
