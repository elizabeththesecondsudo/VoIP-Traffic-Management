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
        Monitor::Monitor(boost::uuids::uuid id, const AudioRelay::SessionEndpoints::Endpoints& endpoints)
            :belong_to_session_(id), endpoints_(endpoints)
        {

        }

        void Monitor::HandleSenderReport(const PacketParser::RtcpSenderReport& sr_packet)
        {
            using namespace AudioTranscoding;

            LOG_DEBUG("Handling RTCP SR packet");
            LOG_DEBUG(std::format("  NTP Seconds: {}", sr_packet.NtpSeconds()));
            LOG_DEBUG(std::format("  NTP Fraction: {}", sr_packet.NtpFraction()));
            LOG_DEBUG(std::format("  RTP Timestamp: {}", sr_packet.RtpTimestamp()));
            LOG_DEBUG(std::format("  Packets Sent: {}", sr_packet.PacketsSent()));
            LOG_DEBUG(std::format("  Octets Sent: {}", sr_packet.OctetsSent()));

            const uint32_t sr_packets_sent = sr_packet.PacketsSent();
            const uint32_t sr_octets_sent = sr_packet.OctetsSent();
            UpdateSenderReportStats(sr_packets_sent, sr_octets_sent);

            const uint32_t sr_ntp_secs = sr_packet.NtpSeconds();
            const uint32_t sr_ntp_fraction = sr_packet.NtpFraction();

            uint32_t now_ntp_secs, now_ntp_frac;
            NowNtp(now_ntp_secs, now_ntp_frac);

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

            const auto& blocks = sr_packet.BlockReports();

            for (const auto& block : blocks)
            {
                if (block.Ssrc() != ssrc_)
                {
                    continue;
                }

                LOG_DEBUG("Block Report:");
                LOG_DEBUG(std::format("  Fraction Lost: {}", block.FractionLost()));
                LOG_DEBUG(std::format("  Total Lost: {}", block.TotalLost()));
                LOG_DEBUG(std::format("  Last Sequence Number: {}", block.LastSeq()));
                LOG_DEBUG(std::format("  Jitter: {}", block.Jitter()));
                LOG_DEBUG(std::format("  Last SR Time: {}", block.LastSrTime()));
                LOG_DEBUG(std::format("  Delay Since Last SR: {}", block.DelaySinceSr()));

                //m_sourceMetrics.lost_rate = static_cast<float>(block.fraction_lost) * 100.0f / 256.0f;
                source_metrics_.jitter_ts = block.Jitter();
                source_metrics_.jitter_ms = static_cast<float>(block.Jitter()) / kConversionFactor;
            }

            ComputeLostRate(sr_packet.PacketsSent());

            auto msg = FrontendComm::JsonMessageBuilder::QosUpdate(endpoints_.rtp, belong_to_session_,
                source_metrics_.lost_rate, source_metrics_.jitter_ms);
            FrontendComm::FrontendBridge::Instance().Send(msg);
        }

        void Monitor::HandleReceptionReport(const PacketParser::RtcpReceptionReport& rr_packet)
        {
            using namespace AudioTranscoding;

            LOG_DEBUG("Handling RTCP RR packet");
            const auto& blocks = rr_packet.BlockReports();

            for (const auto& block : blocks)
            {
                if (block.Ssrc() != ssrc_)
                {
                    continue;
                }

                LOG_DEBUG("Block Report:");
                LOG_DEBUG(std::format("  Fraction Lost: {}", block.FractionLost()));
                LOG_DEBUG(std::format("  Total Lost: {}", block.TotalLost()));
                LOG_DEBUG(std::format("  Last Sequence Number: {}", block.LastSeq()));
                LOG_DEBUG(std::format("  Jitter: {}", block.Jitter()));
                LOG_DEBUG(std::format("  Last SR Time: {}", block.LastSrTime()));
                LOG_DEBUG(std::format("  Delay Since Last SR: {}", block.DelaySinceSr()));

                source_metrics_.lost_rate = static_cast<float>(block.FractionLost()) * 100.0f / 256.0f;
                source_metrics_.jitter_ts = block.Jitter();
                source_metrics_.jitter_ms = static_cast<float>(block.Jitter()) / kConversionFactor;
            }

            auto msg = FrontendComm::JsonMessageBuilder::QosUpdate(endpoints_.rtp, belong_to_session_,
                source_metrics_.lost_rate, source_metrics_.jitter_ms);
            FrontendComm::FrontendBridge::Instance().Send(msg);
        }

        void Monitor::HandleSourceDescription(const PacketParser::RtcpSourceDescription& sdes_packet)
        {
            LOG_DEBUG("Handling RTCP SDES packet");
            const auto& blocks = sdes_packet.Blocks();

            for (auto const& block : blocks)
            {
                if (block.ssrc != ssrc_)
                {
                    continue;
                }

                for (auto const& item : block.items)
                {
                    if (item.type != static_cast<uint8_t>(PacketParser::RtcpSourceDescription::SdesType::Cname))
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

        void Monitor::UpdateReceiveStats(size_t payload_size)
        {
            comm_stats_.bytes_received += payload_size;
            comm_stats_.packets_received++;
        }

        void Monitor::SetSsrc(uint32_t ssrc)
        {
            ssrc_ = ssrc;
        }

        void Monitor::NowNtp(uint32_t& out_secs, uint32_t& out_frac) noexcept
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

        void Monitor::UpdateSenderReportStats(uint32_t packets_sent, uint32_t octets_sent)
        {
            comm_stats_.sr_bytes_sent = octets_sent;
            comm_stats_.sr_packets_sent = packets_sent;
        }

        void Monitor::ComputeLostRate(uint32_t total_sent)
        {
            if (total_sent == 0)
            {
                source_metrics_.lost_rate = 0.0f;
                return;
            }

            const uint64_t received = comm_stats_.packets_received;
            const int64_t lost_packets = static_cast<int64_t>(total_sent) - static_cast<int64_t>(received);
            const uint64_t effective_lost = lost_packets > 0 ? static_cast<uint64_t>(lost_packets) : 0ULL;

            source_metrics_.lost_rate = (static_cast<float>(effective_lost) * 100.0f) /
                static_cast<float>(total_sent);

            LOG_WARNING(std::format(
                "Computed lost rate: {:.3f}% (received={}, sent={}, lost={})",
                source_metrics_.lost_rate, received, total_sent, effective_lost
            ));
        }
	}
}