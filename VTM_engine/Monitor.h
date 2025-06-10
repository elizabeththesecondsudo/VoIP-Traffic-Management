#ifndef MONITOR_H
#define MONITOR_H
#include <iostream>
#include <boost/uuid/uuid.hpp>
#include <string>
#include "Endpoints.h"
#include "Rtcp.h"
#include "JitterBuffer.h"

namespace VTM
{
	namespace QoS
	{
		class Monitor
		{
		public:
			// NTP epoch starts 1900-01-01, UNIX epoch is 1970-01-01:
			static constexpr uint32_t NTP_UNIX_EPOCH_OFFSET = 2208988800U;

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

			Monitor(const boost::uuids::uuid&, const AudioRelay::Endpoints&);
			~Monitor() = default;

			void handle_sr_packets(const PacketParser::RtcpPacket&);
			void handle_rr_packets(const PacketParser::RtcpPacket&);
			void handle_sdes_packets(const PacketParser::RtcpPacket&);

			void update_receive_stats(size_t);
			void set_ssrc(uint32_t);

			uint32_t jitter_ts() const { return m_sourceMetrics.jitter_ts; }
			float jitter_ms() const { return m_sourceMetrics.jitter_ms; }
			float lost_rate() const { return m_sourceMetrics.lost_rate; }
			float latency() const { return m_sourceMetrics.latency; }
			uint64_t bytes_received() const { return m_commStats.bytes_received; }
			uint64_t packets_received() const { return m_commStats.packets_received; }
			uint64_t sr_bytes_sent() const { return m_commStats.sr_bytes_sent; }
			uint64_t sr_packets_sent() const { return m_commStats.sr_packets_sent; }
			uint32_t ssrc() const { return m_ssrc; }
			const std::string& cname() const { return m_cname; }
			const boost::uuids::uuid& session_id() const { return m_belongToSession; }
			const AudioRelay::Endpoints& endpoints() const { return m_endpoints; }

		private:
			// Helper: get now in NTP seconds + fraction
			static void now_ntp(uint32_t&, uint32_t&);
			void update_sr_send_stats(uint32_t, uint32_t);
			void find_lost_rate(uint32_t);

			QosMetrics m_sourceMetrics;
			CommStats m_commStats;
			uint32_t m_ssrc = 0;
			std::string m_cname;
			const boost::uuids::uuid m_belongToSession;
			const AudioRelay::Endpoints& m_endpoints;
		};
	}
}

#endif // !MONITOR_H
