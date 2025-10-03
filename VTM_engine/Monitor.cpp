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
        using Ntp32 = uint32_t; // 32-bit NTP field (seconds or fraction)
        using Ntp64 = uint64_t; // full 64-bit NTP timestamp

        Monitor::Monitor(boost::uuids::uuid id, const AudioRelay::SessionEndpoints::Endpoints& endpoints)
            :belong_to_session_(id), endpoints_(endpoints)
        {

        }

        void Monitor::HandleSenderReport(const PacketParser::RtcpSenderReport& sr_packet)
        {
            LOG_DEBUG(std::format("[QoS][Monitor][SSRC={}] Handling RTCP SR packet", ssrc_));
            LOG_DEBUG(std::format("[QoS][Monitor][SSRC={}] NTP Seconds: {}", ssrc_, sr_packet.NtpSeconds()));
            LOG_DEBUG(std::format("[QoS][Monitor][SSRC={}] NTP Fraction: {}", ssrc_, sr_packet.NtpFraction()));
            LOG_DEBUG(std::format("[QoS][Monitor][SSRC={}] RTP Timestamp: {}", ssrc_, sr_packet.RtpTimestamp()));
            LOG_DEBUG(std::format("[QoS][Monitor][SSRC={}] Packets Sent: {}", ssrc_, sr_packet.PacketsSent()));
            LOG_DEBUG(std::format("[QoS][Monitor][SSRC={}] Octets Sent: {}", ssrc_, sr_packet.OctetsSent()));

            UpdateSenderReportStats(sr_packet.PacketsSent(), sr_packet.OctetsSent());

            CalculateLatencyFromSenderReport(sr_packet);

            for (const auto& block : sr_packet.BlockReports())
            {
                if (block.Ssrc() != ssrc_)
                {
                    continue;
                }

                LOG_DEBUG(std::format("[QoS][Monitor][SSRC={}] Block Report inside SR:", ssrc_));
                LOG_DEBUG(std::format("[QoS][Monitor][SSRC={}]   Fraction Lost: {}", ssrc_, block.FractionLost()));
                LOG_DEBUG(std::format("[QoS][Monitor][SSRC={}]   Jitter: {}", ssrc_, block.Jitter()));

                UpdateJitterFromBlock(block);
            }

            SendFrontendQosUpdate();
        }

        void Monitor::HandleReceptionReport(const PacketParser::RtcpReceptionReport& rr_packet)
        {
            LOG_DEBUG(std::format("[QoS][Monitor][SSRC={}] Handling RTCP RR packet", ssrc_));
            const auto& blocks = rr_packet.BlockReports();

            if (blocks.empty()) 
            {
                LOG_WARNING(std::format("[QoS][Monitor][SSRC={}] Received RTCP RR with no report blocks", ssrc_));
                return;
            }

            for (const auto& block : blocks)
            {
                if (block.Ssrc() != ssrc_) 
                {
                    continue;
                }

                LOG_DEBUG(std::format("[QoS][Monitor][SSRC={}] Block Report:", ssrc_));
                LOG_DEBUG(std::format("[QoS][Monitor][SSRC={}]   Fraction Lost: {}", ssrc_, block.FractionLost()));
                LOG_DEBUG(std::format("[QoS][Monitor][SSRC={}]   Total Lost: {}", ssrc_, block.TotalLost()));
                LOG_DEBUG(std::format("[QoS][Monitor][SSRC={}]   Last Sequence Number: {}", ssrc_, block.LastSeq()));
                LOG_DEBUG(std::format("[QoS][Monitor][SSRC={}]   Jitter: {}", ssrc_, block.Jitter()));
                LOG_DEBUG(std::format("[QoS][Monitor][SSRC={}]   Last SR Time: {}", ssrc_, block.LastSrTime()));
                LOG_DEBUG(std::format("[QoS][Monitor][SSRC={}]   Delay Since Last SR: {}", ssrc_, block.DelaySinceSr()));

                source_metrics_.lost_rate = static_cast<float>(block.FractionLost()) * 100.0f / 256.0f;

                UpdateJitterFromBlock(block);
                ComputeRttFromReceptionReport(block);
            }

            SendFrontendQosUpdate();
        }

        void Monitor::HandleSourceDescription(const PacketParser::RtcpSourceDescription& sdes_packet)
        {
            LOG_DEBUG("Handling RTCP SDES packet");
            const auto& blocks = sdes_packet.Blocks();

            for (const auto& block : blocks)
            {
                if (block.ssrc != ssrc_)
                {
                    continue;
                }

                for (const auto& item : block.items)
                {
                    using SdesType = PacketParser::RtcpSourceDescription::SdesType;

                    const bool is_cname = (item.type == static_cast<uint8_t>(SdesType::Cname));
                    if (!is_cname)
                    {
                        continue;
                    }

                    std::string new_cname(item.data.begin(), item.data.end());

                    if (cname_.empty())
                    {
                        cname_ = std::move(new_cname);
                        LOG_INFO(std::format("[QoS][Monitor][SSRC={}] CNAME set to '{}'", ssrc_, cname_));
                    }
                    else if (cname_ != new_cname)
                    {
                        LOG_WARNING(std::format("[QoS][Monitor][SSRC={}] CNAME anomaly: '{}' -> '{}' (ignored)", ssrc_, cname_, new_cname));
                    }

                    break;
                }

                break; 
            }
        }


        void Monitor::UpdateReceiveStats(size_t payload_size) noexcept
        {
            comm_stats_.bytes_received += payload_size;
            comm_stats_.packets_received++;
        }

        void Monitor::SetSsrc(uint32_t ssrc) noexcept
        {
            ssrc_ = ssrc;
        }

        void Monitor::UpdateJitterFromBlock(const PacketParser::RtcpBlockReport& block) noexcept
        {
            source_metrics_.jitter_ts = block.Jitter();
            source_metrics_.jitter_ms = static_cast<float>(block.Jitter()) / AudioTranscoding::kConversionFactor;
        }

        void Monitor::CalculateLatencyFromSenderReport(const PacketParser::RtcpSenderReport& sr_packet)
        {
            const auto [local_ntp_seconds, local_ntp_fraction] = NowNtp();
            /*
            * Compute the delta between local and remote NTP timestamps
            * By subtracting them, we estimate how long ago the sender sent the SR.
            */
            int64_t delta_secs = static_cast<int64_t>(local_ntp_seconds) - sr_packet.NtpSeconds();
            int64_t delta_frac = static_cast<int64_t>(local_ntp_fraction) - sr_packet.NtpFraction();
            /*
            * Adjust negative fractional result
            * If the fractional difference is negative, borrow 1 second
            * and normalize the fractional part back into [0, 2^32].
            */
            if (delta_frac < 0)
            {
                delta_secs -= 1;
                delta_frac += (1LL << 32);
            }

            source_metrics_.estimated_latency_ms =
                static_cast<float>(delta_secs) * 1000.0f +
                static_cast<float>(delta_frac) * 1000.0f / static_cast<float>(1ULL << 32);
        }

        std::pair<Ntp32, Ntp32> Monitor::NowNtp() noexcept
        {
            constexpr uint32_t kNtpUnixEpochOffset = 2208988800U; // Difference between NTP (1900) and UNIX (1970) epochs
            
            // Get current system time since UNIX epoch
            using namespace std::chrono;
            auto now = system_clock::now();
            auto since_unix = now.time_since_epoch();

            // Extract the integral seconds portion
            uint64_t unix_secs = duration_cast<seconds>(since_unix).count();
            // Extract the fractional part (in nanoseconds)
            uint64_t unix_frac = duration_cast<nanoseconds>(since_unix - seconds(unix_secs)).count();
            // Convert UNIX seconds to NTP seconds by adding the epoch offset
            Ntp32 now_ntp_secs = static_cast<Ntp32>(unix_secs + kNtpUnixEpochOffset);
            /*
            * Convert fractional nanoseconds to NTP fractional units
            * The NTP fraction field has 2^32 units per second,
            * so we scale the nanoseconds accordingly:
            * fraction = (nanoseconds * 2^32) / 1e9
            */
            Ntp32 now_ntp_frac = static_cast<Ntp32>((unix_frac * (static_cast<uint64_t>(1) << 32)) / 1000000000ULL);

            return { now_ntp_secs, now_ntp_frac };
        }

        void Monitor::UpdateSenderReportStats(uint32_t packets_sent, uint32_t octets_sent) noexcept
        {
            comm_stats_.sr_bytes_sent = octets_sent;
            comm_stats_.sr_packets_sent = packets_sent;
        }
        
        void Monitor::ComputeRttFromReceptionReport(const PacketParser::RtcpBlockReport& block) noexcept
        {
            /*
            * Ensure we have valid timing info
            * If no prior Sender Report was received (LSR=0, DLSR=0), skip.
            */
            if (block.LastSrTime() == 0 && block.DelaySinceSr() == 0)
            {
                LOG_DEBUG(std::format("[QoS][Monitor][SSRC={}] Skipping RTT computation - no prior SR received", ssrc_));
                return;
            }

            /*
            * Get local time in NTP 64-bit format:
            *    - upper 32 bits = seconds
            *    - lower 32 bits = fraction
            */
            const auto [local_ntp_seconds, local_ntp_fraction] = NowNtp();
            const Ntp64 local_ntp_time = (static_cast<Ntp64>(local_ntp_seconds) << 32) | local_ntp_fraction;
            /*
            * Extract timing values from the block report
            *    LSR  = middle 32 bits of SR timestamp (sent previously)
            *    DLSR = delay since last SR (measured by remote peer)
            */
            const Ntp64 last_sr_timestamp = block.LastSrTime();
            const Ntp64 delay_since_last_sr = block.DelaySinceSr();

            /*
            * Compute RTT in NTP units (64-bit precision)
            *    Formula: RTT = A - (LSR + DLSR)
            * where A = current NTP time at receiver
            */
            const int64_t rtt_ntp_units = static_cast<int64_t>(local_ntp_time) -
                (static_cast<int64_t>(last_sr_timestamp) + static_cast<int64_t>(delay_since_last_sr));

            if (rtt_ntp_units <= 0)
            {
                LOG_WARNING(std::format("[QoS][Monitor][SSRC={}] Invalid or negative RTT value - ignoring", ssrc_));
                return;
            }

            // Convert from NTP units to seconds and then to milliseconds, each NTP fractional unit = 1 / 2^32 seconds
            constexpr double kNtpToSeconds = 1.0 / static_cast<double>(1ULL << 32);
            const double rtt_seconds = static_cast<double>(rtt_ntp_units) * kNtpToSeconds;
            const float rtt_ms = static_cast<float>(rtt_seconds * 1000.0);

            // Sanity check: ignore unreasonable values
            if (rtt_ms > 0.0f && rtt_ms < 10000.0f)
            {
                source_metrics_.rtt_ms = rtt_ms;
                LOG_DEBUG(std::format("[QoS][Monitor][SSRC={}] Computed RTT: {:.3f} ms "
                    "(local_ntp=0x{:016X}, LSR=0x{:08X}, DLSR=0x{:08X})",
                    ssrc_, rtt_ms, local_ntp_time, last_sr_timestamp, delay_since_last_sr));
            }
            else
            {
                LOG_WARNING(std::format("[QoS][Monitor][SSRC={}] Ignoring abnormal RTT value: {:.3f} ms", ssrc_, rtt_ms));
            }
        }

        void Monitor::SendFrontendQosUpdate() const 
        {
            auto msg = FrontendComm::JsonMessageBuilder::QosUpdate(
                endpoints_.rtp,
                belong_to_session_,
                source_metrics_.lost_rate,
                source_metrics_.jitter_ms
            );
            FrontendComm::FrontendBridge::Instance().Send(msg);
        }
	}
}