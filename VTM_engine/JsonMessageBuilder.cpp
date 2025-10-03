#include "JsonMessageBuilder.h"
#include <boost/uuid/uuid_io.hpp>
#include <iomanip>  
#include <sstream>
#include "Logger.h"
#include "Typedefs.h"


namespace VTM
{
    namespace FrontendComm
    {
		namespace JsonMessageBuilder
		{
			namespace
			{
				std::stringstream Time()
				{
					auto now = std::chrono::system_clock::now();
					auto t = std::chrono::system_clock::to_time_t(now);
					std::stringstream ss;
					ss << std::put_time(gmtime(&t), "%FT%TZ");

					return ss;
				}
			}

			boost::json::object SessionInit(const SourceConfigPair& session_config, boost::uuids::uuid session_id)
			{
				boost::json::object msg;
				msg["type"] = "session_init";
				msg["session_id"] = to_string(session_id);

				auto ss = Time();
				msg["start_time"] = ss.str();

				const auto& cfgA = session_config.first;
				const auto& cfgB = session_config.second;

				boost::json::object sourceA_obj;
				sourceA_obj["ip"] = cfgA.ip;
				sourceA_obj["rtp_port"] = cfgA.rtp_port;
				sourceA_obj["rtcp_port"] = cfgA.rtcp_port;
				sourceA_obj["codec"] = cfgA.codec;
				sourceA_obj["max_packet_size"] = cfgA.max_packet_size;

				boost::json::object sourceB_obj;
				sourceB_obj["ip"] = cfgB.ip;
				sourceB_obj["rtp_port"] = cfgB.rtp_port;
				sourceB_obj["rtcp_port"] = cfgB.rtcp_port;
				sourceB_obj["codec"] = cfgB.codec;
				sourceB_obj["max_packet_size"] = cfgB.max_packet_size;

				msg["sourceA"] = sourceA_obj;
				msg["sourceB"] = sourceB_obj;

				return msg;
			}

			boost::json::object JsonMessageBuilder::SessionEnd(boost::uuids::uuid session_id)
			{
				boost::json::object msg;

				msg["type"] = "session_end";
				msg["session_id"] = to_string(session_id);

				auto ss = Time();
				msg["end_time"] = ss.str();

				return msg;
			}

			boost::json::object JsonMessageBuilder::Talking(const udp::endpoint& endpoint, boost::uuids::uuid session_id)
			{
				boost::json::object msg;

				msg["type"] = "talking";
				msg["session_id"] = to_string(session_id);
				msg["source"] = endpoint.address().to_string() + ":" + std::to_string(endpoint.port());

				return msg;
			}

			boost::json::object JsonMessageBuilder::Disconnected(const udp::endpoint& endpoint, boost::uuids::uuid session_id)
			{
				boost::json::object msg;

				msg["type"] = "disconnected";
				msg["session_id"] = to_string(session_id);
				msg["source"] = endpoint.address().to_string() + ":" + std::to_string(endpoint.port());

				return msg;
			}

			boost::json::object JsonMessageBuilder::QosUpdate(const udp::endpoint& endpoint, boost::uuids::uuid session_id,
				float packet_loss, float jitter)
			{
				boost::json::object msg;

				msg["type"] = "qos_update";
				msg["session_id"] = to_string(session_id);
				msg["source"] = endpoint.address().to_string() + ":" + std::to_string(endpoint.port());
				msg["packet_loss"] = packet_loss;
				msg["jitter"] = jitter;

				return msg;
			}

			std::expected<boost::json::object, FrontendError> ParseJsonObject(const std::string& text)
			{
				boost::system::error_code ec;
				auto value = boost::json::parse(text, ec);

				if (ec)
				{
					return std::unexpected(FrontendError(ec, FrontendError::ErrorCode::Read));
				}

				if (!value.is_object())
				{
					ec = make_error_code(boost::system::errc::invalid_argument);
					return std::unexpected(FrontendError(ec, FrontendError::ErrorCode::Read));
				}

				return value.as_object();
			}
		}
    }
}