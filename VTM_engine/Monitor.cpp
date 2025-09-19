#include "Monitor.h"
#include <chrono>
#include "Logger.h"
#include "JsonMessageBuilder.h"
#include "FrontendBridge.h"
#include "Codec.h"

namespace VTM
{
	namespace QoS
	{
        Monitor::Monitor(boost::uuids::uuid id, const AudioRelay::Endpoints& endpoints)
            :belong_to_session_(id), endpoints_(endpoints)
        {

        }

        void Monitor::handle_sr_packets(const PacketParser::RtcpPacket& sr_packet)
        {
            using namespace AudioTranscoding;

            auto sr_opt = sr_packet.sender_report();
            if (!sr_opt.has_value() || !sr_opt->flag())
            {
                LOG_WARNING("Invalid or missing Sender Report.");
                return;
            }
            const auto& sr = *sr_opt;

            LOG_DEBUG("Handling RTCP SR packet");
            LOG_DEBUG(std::format("  NTP Seconds: {}", sr.NTP_seconds()));
            LOG_DEBUG(std::format("  NTP Fraction: {}", sr.NTP_fraction()));
            LOG_DEBUG(std::format("  RTP Timestamp: {}", sr.RTP_timestamp()));
            LOG_DEBUG(std::format("  Packets Sent: {}", sr.packets_sent()));
            LOG_DEBUG(std::format("  Octets Sent: {}", sr.octets_sent()));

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

            source_metrics_.latency =
                static_cast<float>(delta_secs) * 1000.0 +
                (static_cast<float>(delta_frac) * 1000.0
                    / static_cast<float>((static_cast<uint64_t>(1) << 32)));

            const auto& blocks = sr.block_reports();

            for (auto const& block : blocks)
            {
                if (block.ssrc != ssrc_)
                {
                    continue;
                }

                LOG_DEBUG("Block Report:");
                LOG_DEBUG(std::format("  Fraction Lost: {}", block.fraction_lost));
                LOG_DEBUG(std::format("  Total Lost: {}", block.total_lost));
                LOG_DEBUG(std::format("  Last Sequence Number: {}", block.last_seq));
                LOG_DEBUG(std::format("  Jitter: {}", block.jitter));
                LOG_DEBUG(std::format("  Last SR Time: {}", block.last_SR_time));
                LOG_DEBUG(std::format("  Delay Since Last SR: {}", block.delay_since_SR));

                //m_sourceMetrics.lost_rate = static_cast<float>(block.fraction_lost) * 100.0f / 256.0f;
                source_metrics_.jitter_ts = block.jitter;
                source_metrics_.jitter_ms = static_cast<float>(block.jitter) / kConversionFactor;
            }

            find_lost_rate(sr.packets_sent());

            auto msg = FrontendComm::JsonMessageBuilder::qos_update(endpoints_.rtp, belong_to_session_,
                source_metrics_.lost_rate, source_metrics_.jitter_ms);
            FrontendComm::FrontendBridge::get_instance().send(msg);
        }

        void Monitor::handle_rr_packets(const PacketParser::RtcpPacket& rr_packet)
        {
            using namespace AudioTranscoding;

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
                if (block.ssrc != ssrc_)
                {
                    continue;
                }

                LOG_DEBUG("Block Report:");
                LOG_DEBUG(std::format("  Fraction Lost: {}", block.fraction_lost));
                LOG_DEBUG(std::format("  Total Lost: {}", block.total_lost));
                LOG_DEBUG(std::format("  Last Sequence Number: {}", block.last_seq));
                LOG_DEBUG(std::format("  Jitter: {}", block.jitter));
                LOG_DEBUG(std::format("  Last SR Time: {}", block.last_SR_time));
                LOG_DEBUG(std::format("  Delay Since Last SR: {}", block.delay_since_SR));

                source_metrics_.lost_rate = static_cast<float>(block.fraction_lost) * 100.0f / 256.0f;
                source_metrics_.jitter_ts = block.jitter;
                source_metrics_.jitter_ms = static_cast<float>(block.jitter) / kConversionFactor;
            }

            auto msg = FrontendComm::JsonMessageBuilder::qos_update(endpoints_.rtp, belong_to_session_,
                source_metrics_.lost_rate, source_metrics_.jitter_ms);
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
                if (block.ssrc != ssrc_)
                {
                    continue;
                }

                for (auto const& item : block.items)
                {
                    if (item.type != static_cast<uint8_t>(PacketParser::SourceDescription::SdesType::Cname))
                    {
                        continue;
                    }

                    std::string new_cname(item.data.begin(), item.data.end());

                    if (cname_.empty())
                    {
                        cname_ = new_cname;
                    }
                    else if (cname_ != new_cname)
                    {
                        LOG_INFO(std::format("CNAME for SSRC {} changed from '{}' to '{}'", ssrc_, cname_, new_cname));
                        std::string old = std::move(cname_);
                        cname_ = std::move(new_cname);
                    }
                }
            }
        }

        void Monitor::set_ssrc(uint32_t ssrc)
        {
            ssrc_ = ssrc;
        }

        void Monitor::update_receive_stats(size_t payload_size)
        {
            comm_stats_.bytes_received += payload_size;
            comm_stats_.packets_received++;
        }

        void Monitor::update_sr_send_stats(uint32_t packets_sent, uint32_t octets_sent)
        {
            comm_stats_.sr_bytes_sent = octets_sent;
            comm_stats_.sr_packets_sent = packets_sent;
        }

		void Monitor::now_ntp(uint32_t& out_secs, uint32_t& out_frac) noexcept
		{
            constexpr uint32_t kNtpUnixEpochOffset = 2208988800U; // NTP epoch starts 1900-01-01, UNIX epoch is 1970-01-01
            using namespace std::chrono;
            auto now = system_clock::now();
            auto since_unix = now.time_since_epoch();

            uint64_t unix_secs = duration_cast<seconds>(since_unix).count();
            uint64_t unix_frac = duration_cast<nanoseconds>(since_unix - seconds(unix_secs)).count();

            out_secs = static_cast<uint32_t>(unix_secs + kNtpUnixEpochOffset);
 
            out_frac = static_cast<uint32_t>((unix_frac * (static_cast<uint64_t>(1) << 32)) / 1000000000ULL);
		}

        void Monitor::find_lost_rate(uint32_t total_sent)
        {
            // Reset to zero if nothing was sent
            if (total_sent == 0)
            {
                source_metrics_.lost_rate = 0.0f;
                return;
            }

            // Use 64-bit to avoid overflow
            const uint64_t received = comm_stats_.packets_received;
            // Clamp so we never get a huge underflowed value
            const uint64_t lost = (received > total_sent) ? 0 : (static_cast<uint64_t>(total_sent) - received);
            // Compute percentage
            source_metrics_.lost_rate = 100.0f * static_cast<float>(lost) / static_cast<float>(total_sent);

            LOG_WARNING(std::format(
                "Updated lost rate: {:.2f}% | PacketsReceived={} TotalSent={} TotalLost={}",
                source_metrics_.lost_rate, received, total_sent, lost
            ));
        }
	}
}