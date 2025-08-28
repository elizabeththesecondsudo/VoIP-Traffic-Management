#ifndef MONITOR_H
#define MONITOR_H

#include <iostream>
#include <boost/uuid/uuid.hpp>
#include <string>
#include <string_view>
#include "Endpoints.h"
#include "RtcpCompoundPacket.h"

namespace VTM
{
	namespace QoS
	{
		class Monitor
		{
		public:
			struct QosMetrics
			{
				uint32_t jitter_ts = 0;
				float jitter_ms = 0.0f;
				float lost_rate = 0.0f;
				float latency = 0.0f;
			};
			struct CommStats
			{
				uint64_t bytes_received = 0;
				uint64_t packets_received = 0;
				uint64_t sr_bytes_sent = 0;
				uint64_t sr_packets_sent = 0;
			};

			Monitor(boost::uuids::uuid id, const AudioRelay::Endpoints& endpoints);
			~Monitor() noexcept = default;

			void handle_sr_packets(const PacketParser::RtcpPacket& sr_packet);
			void handle_rr_packets(const PacketParser::RtcpPacket& rr_packet);
			void handle_sdes_packets(const PacketParser::RtcpPacket& sdes_packet);

			void update_receive_stats(size_t payload_size);
			void set_ssrc(uint32_t ssrc);

			uint32_t jitter_ts() const noexcept { return source_metrics_.jitter_ts; }
			float jitter_ms() const noexcept { return source_metrics_.jitter_ms; }
			float lost_rate() const noexcept { return source_metrics_.lost_rate; }
			float latency() const noexcept { return source_metrics_.latency; }
			uint64_t bytes_received() const noexcept { return comm_stats_.bytes_received; }
			uint64_t packets_received() const noexcept { return comm_stats_.packets_received; }
			uint64_t sr_bytes_sent() const noexcept { return comm_stats_.sr_bytes_sent; }
			uint64_t sr_packets_sent() const noexcept { return comm_stats_.sr_packets_sent; }
			uint32_t ssrc() const noexcept { return ssrc_; }
			std::string_view cname() const noexcept { return cname_; }
			const boost::uuids::uuid& session_id() const noexcept { return belong_to_session_; }
			const AudioRelay::Endpoints& endpoints() const noexcept { return endpoints_; }

		private:
			static void now_ntp(uint32_t& out_secs, uint32_t& out_frac) noexcept; // Helper: get now in NTP seconds + fraction
			void update_sr_send_stats(uint32_t packets_sent, uint32_t octets_sent);
			void find_lost_rate(uint32_t total_sent);

			QosMetrics source_metrics_;
			CommStats comm_stats_;
			uint32_t ssrc_ = 0;
			std::string cname_;
			const boost::uuids::uuid belong_to_session_;
			const AudioRelay::Endpoints& endpoints_;
		};
	}
}

#endif // !MONITOR_H
