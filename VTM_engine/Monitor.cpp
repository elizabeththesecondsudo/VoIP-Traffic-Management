#include "Monitor.h"
#include <chrono>
#include "Logger.h"
#include "JsonMessageBuilder.h"
#include "FrontendBridge.h"

namespace VTM
{
	namespace QoS
	{
        Monitor::Monitor(const boost::uuids::uuid& id, const AudioRelay::Endpoints& endpoints)
            :m_belongToSession(id), m_endpoints(endpoints)
        {

        }

        void Monitor::handle_sr_packets(const PacketParser::RtcpPacket& sr_packet)
        {
            auto sr_opt = sr_packet.sender_report();
            if (!sr_opt.has_value() || !sr_opt->flag())
            {
                LOG_WARNING("Invalid or missing Sender Report.");
                return;
            }
            const auto& sr = *sr_opt;

            LOG_DEBUG("Handling RTCP SR packet");
            LOG_DEBUG("  NTP Seconds: " + std::to_string(sr.NTP_seconds()));
            LOG_DEBUG("  NTP Fraction: " + std::to_string(sr.NTP_fraction()));
            LOG_DEBUG("  RTP Timestamp: " + std::to_string(sr.RTP_timestamp()));
            LOG_DEBUG("  Packets Sent: " + std::to_string(sr.packets_sent()));
            LOG_DEBUG("  Octets Sent: " + std::to_string(sr.octets_sent()));

            uint32_t sr_packets_sent = sr.packets_sent();
            uint32_t sr_octets_sent = sr.octets_sent();
            update_sr_send_stats(sr_packets_sent, sr_octets_sent);

            uint32_t sr_ntp_secs = sr.NTP_seconds();
            uint32_t sr_ntp_fraction = sr.NTP_fraction();

            uint32_t now_ntp_secs, now_ntp_frac;
            now_ntp(now_ntp_secs, now_ntp_frac);

            int64_t delta_secs = static_cast<int64_t>(now_ntp_secs)
                - static_cast<int64_t>(sr_ntp_secs);
            int64_t delta_frac = static_cast<int64_t>(now_ntp_frac)
                - static_cast<int64_t>(sr_ntp_fraction);

            if (delta_frac < 0)
            {
                delta_secs -= 1;
                delta_frac += static_cast<int64_t>(1) << 32;
            }

            m_sourceMetrics.latency =
                static_cast<float>(delta_secs) * 1000.0 +
                (static_cast<float>(delta_frac) * 1000.0
                    / static_cast<float>((static_cast<uint64_t>(1) << 32)));

            const auto& blocks = sr.block_reports();

            for (auto const& block : blocks)
            {
                if (block.ssrc != m_ssrc)
                    continue;

                LOG_DEBUG("Block Report:");
                LOG_DEBUG("  Fraction Lost: " + std::to_string(block.fraction_lost));
                LOG_DEBUG("  Total Lost: " + std::to_string(block.total_lost));
                LOG_DEBUG("  Last Sequence Number: " + std::to_string(block.last_seq));
                LOG_DEBUG("  Jitter: " + std::to_string(block.jitter));
                LOG_DEBUG("  Last SR Time: " + std::to_string(block.last_SR_time));
                LOG_DEBUG("  Delay Since Last SR: " + std::to_string(block.delay_since_SR));

                //m_sourceMetrics.lost_rate = static_cast<float>(block.fraction_lost) * 100.0f / 256.0f;
                m_sourceMetrics.jitter_ts = block.jitter;
                m_sourceMetrics.jitter_ms = static_cast<float>(block.jitter) / 8.0f;
            }

            find_lost_rate(sr.packets_sent());

            auto msg = FrontendComm::JsonMessageBuilder::qos_update(m_endpoints.rtp, m_belongToSession,
                m_sourceMetrics.lost_rate, m_sourceMetrics.jitter_ms);
            FrontendComm::FrontendBridge::get_instance().send(msg);
        }

        void Monitor::handle_rr_packets(const PacketParser::RtcpPacket& rr_packet)
        {
            auto rr_opt = rr_packet.reception_report();
            if (!rr_opt.has_value() || !rr_opt->flag())
            {
                LOG_WARNING("Invalid or missing Reception Report.");
                return;
            }
            const auto& rr = *rr_opt;
            const auto& blocks = rr.block_reports();

            LOG_DEBUG("Handling RTCP RR packet");

            for (auto const& block : blocks)
            {
                if (block.ssrc != m_ssrc)
                    continue;

                LOG_DEBUG("Block Report:");
                LOG_DEBUG("  Fraction Lost: " + std::to_string(block.fraction_lost));
                LOG_DEBUG("  Total Lost: " + std::to_string(block.total_lost));
                LOG_DEBUG("  Last Sequence Number: " + std::to_string(block.last_seq));
                LOG_DEBUG("  Jitter: " + std::to_string(block.jitter));
                LOG_DEBUG("  Last SR Time: " + std::to_string(block.last_SR_time));
                LOG_DEBUG("  Delay Since Last SR: " + std::to_string(block.delay_since_SR));

                m_sourceMetrics.lost_rate = static_cast<float>(block.fraction_lost) * 100.0f / 256.0f;
                m_sourceMetrics.jitter_ts = block.jitter;
                m_sourceMetrics.jitter_ms = static_cast<float>(block.jitter) / 8.0f;
            }

            auto msg = FrontendComm::JsonMessageBuilder::qos_update(m_endpoints.rtp, m_belongToSession,
                m_sourceMetrics.lost_rate, m_sourceMetrics.jitter_ms);
            FrontendComm::FrontendBridge::get_instance().send(msg);
        }

        void Monitor::handle_sdes_packets(const PacketParser::RtcpPacket& sdes_packet)
        {
            auto sdes_opt = sdes_packet.source_description();
            if (!sdes_opt.has_value() || !sdes_opt->flag())
            {
                LOG_WARNING("Invalid or missing SDES packet.");
                return;
            }
            const auto& sdes = *sdes_opt;

            LOG_DEBUG("Handling RTCP SDES packet");

            for (auto const& block : sdes.blocks())
            {
                if (block.ssrc != m_ssrc)
                    continue;

                for (auto const& item : block.items) {
                    if (item.type != PacketParser::SourceDescription::RTCP_SDES_CNAME)
                        continue;

                    std::string new_cname(item.data.begin(), item.data.end());

                    if (m_cname.empty())
                    {
                        m_cname = new_cname;
                    }
                    else if (m_cname != new_cname)
                    {
                        LOG_INFO("CNAME for SSRC " + std::to_string(m_ssrc)
                            + " changed from '" + m_cname
                            + "' to '" + new_cname + "'");

                        std::string old = std::move(m_cname);
                        m_cname = std::move(new_cname);
                    }
                }
            }
        }

        void Monitor::set_ssrc(uint32_t ssrc)
        {
            m_ssrc = ssrc;
        }

        void Monitor::update_receive_stats(size_t payload_size)
        {
            m_commStats.bytes_received += payload_size;
            m_commStats.packets_received++;
        }

        void Monitor::update_sr_send_stats(uint32_t packets_sent, uint32_t octets_sent)
        {
            m_commStats.sr_bytes_sent = octets_sent;
            m_commStats.sr_packets_sent = packets_sent;
        }

		void Monitor::now_ntp(uint32_t& out_secs, uint32_t& out_frac)
		{
            using namespace std::chrono;
            auto now = system_clock::now();
            auto since_unix = now.time_since_epoch();

            uint64_t unix_secs = duration_cast<seconds>(since_unix).count();
            uint64_t unix_frac = duration_cast<nanoseconds>(since_unix - seconds(unix_secs)).count();

            out_secs = static_cast<uint32_t>(unix_secs + NTP_UNIX_EPOCH_OFFSET);
 
            out_frac = static_cast<uint32_t>((unix_frac * (static_cast<uint64_t>(1) << 32)) / 1000000000ULL);
		}

        void Monitor::find_lost_rate(uint32_t total_sent)
        {
            if (total_sent == 0)
            {
                m_sourceMetrics.lost_rate = 0.0f;
                return;
            }

            auto total_lost = total_sent - m_commStats.packets_received;
            m_sourceMetrics.lost_rate = static_cast<float>(total_lost) / static_cast<float>(total_sent) * 100.0f;

            LOG_WARNING("Updated lost rate: " + std::to_string(m_sourceMetrics.lost_rate) + "% | "
                "PacketsReceived=" + std::to_string(m_commStats.packets_received) +
                " TotalSent=" + std::to_string(total_sent) +
                " TotalLost=" + std::to_string(total_lost));
        }
	}
}