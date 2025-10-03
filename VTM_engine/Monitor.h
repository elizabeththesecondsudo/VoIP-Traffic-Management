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
            // === Nested Types ===
            struct QosMetrics
            {
                uint32_t jitter_ts = 0;
                float jitter_ms = 0.0f;
                float lost_rate = 0.0f;
                float estimated_latency_ms = 0.0f; 
                float rtt_ms = 0.0f;
            };

            struct CommStats
            {
                uint64_t bytes_received = 0;
                uint64_t packets_received = 0;
                uint64_t sr_bytes_sent = 0;
                uint64_t sr_packets_sent = 0;
            };

        public:
            // === Lifecycle ===
            Monitor(boost::uuids::uuid id, const AudioRelay::SessionEndpoints::Endpoints& endpoints);
            ~Monitor() noexcept = default;

        public:
            // === Public API ===
            void HandleSenderReport(const PacketParser::RtcpSenderReport& sr_packet);
            void HandleReceptionReport(const PacketParser::RtcpReceptionReport& rr_packet);
            void HandleSourceDescription(const PacketParser::RtcpSourceDescription& sdes_packet);
            void UpdateReceiveStats(size_t payload_size) noexcept;
            void SetSsrc(uint32_t ssrc) noexcept;

        public:
            // === Accessors ===
            const QosMetrics& SourceStats() const noexcept { return source_metrics_; }
            const CommStats& CommunicationStats() const noexcept { return comm_stats_; }
            uint32_t Ssrc() const noexcept { return ssrc_; }
            std::string_view Cname() const noexcept { return cname_; }
            const boost::uuids::uuid& SessionId() const noexcept { return belong_to_session_; }
            const AudioRelay::SessionEndpoints::Endpoints& Endpoints() const noexcept { return endpoints_; }

        private:
            // === Internal Helpers ===
            void UpdateJitterFromBlock(const PacketParser::RtcpBlockReport& block) noexcept;
            void CalculateLatencyFromSenderReport(const PacketParser::RtcpSenderReport& sr_packet);
            static std::pair<uint32_t, uint32_t> NowNtp() noexcept;
            void UpdateSenderReportStats(uint32_t packets_sent, uint32_t octets_sent) noexcept;
            void ComputeRttFromReceptionReport(const PacketParser::RtcpBlockReport& block) noexcept;
            void SendFrontendQosUpdate() const;

        private:
            // === Internal State ===
            QosMetrics source_metrics_;
            CommStats comm_stats_;
            uint32_t ssrc_ = 0;
            std::string cname_;
            const boost::uuids::uuid belong_to_session_;
            const AudioRelay::SessionEndpoints::Endpoints& endpoints_;
        };
    }
}

#endif // MONITOR_H
