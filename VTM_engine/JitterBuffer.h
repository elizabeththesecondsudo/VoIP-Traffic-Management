#ifndef JITTER_BUFFER_H
#define JITTER_BUFFER_H

#include <deque>
#include <array>
#include <memory>
#include <optional>
#include <string_view>
#include "Rtp.h"
#include "PlcHandler.h"
#include "DelayEstimator.h"

namespace VTM
{
    namespace PacketHandler
    {
        class JitterBuffer
        {
        public:
            // === Enumerations ===
            enum class StatusCode
            {
                Ok,
                Duplicate,
                Late,
                Overflow,
                Rejected,
                Concealed,
                Reset,
                Empty,
                DelayIncreased,
                DelayDecreased
            };

        public:
            // === Nested Types ===
            class Status
            {
            public:
                Status(StatusCode code) noexcept : code_(code) {}
                ~Status() noexcept = default;

                operator bool() const noexcept { return code_ == StatusCode::Ok; }
                std::string_view Message() const noexcept;

            private:
                StatusCode code_;
            };

            struct Packet
            {
                std::shared_ptr<std::vector<uint8_t>> data;
                uint32_t timestamp = 0;
                uint16_t sequence_number = 0;
                uint32_t duration = 0;
                std::unique_ptr<PacketParser::RtpPacket> rtp_obj;
                uint32_t arrival = 0;

                Packet() = default;

                Packet(const std::shared_ptr<std::vector<uint8_t>>& data_ptr,
                    std::unique_ptr<PacketParser::RtpPacket> packet)
                    : data(data_ptr),
                    timestamp(packet->Header().timestamp),
                    sequence_number(packet->Header().sequence_number),
                    duration(packet->Metadata().duration_ts),
                    rtp_obj(std::move(packet))
                {
                }
            };

        public:
            // === Lifecycle ===
            JitterBuffer(int delay_step = 160) noexcept;
            ~JitterBuffer() noexcept = default;

        public:
            // === Core API ===
            void Push(std::shared_ptr<std::vector<uint8_t>> data, std::unique_ptr<PacketParser::RtpPacket> rtp_obj, Status& status);
            std::optional<Packet> Pop(uint32_t desired_duration, Status& status);
            void AdvanceTime(Status& status);

        public:
            // === Configuration ===
            void SetMaxLateRate(int max_late_rate) noexcept;
            void SetBufferSteps(int step) noexcept;
            void SetArrivalTolerance(int tolerance) noexcept;
            void SetConcealer(uint32_t ssrc, std::string_view codec);

        public:
            // === Accessors ===
            size_t GetAvailablePacketCount() const noexcept;

        private:
            // === Internal Processing ===
            void RecalculateDelay(Status& status);
            void CleanOldPackets();
            bool IsDuplicatePacket(const Packet& packet) const noexcept;
            std::deque<Packet>::iterator FindOldestTimestamp();
            void SyncPlayoutTimestampToOldest();
            void HandleInterpolationRequest(Packet& packet, uint32_t desired_duration);

        private:
            // === Packet Selection ===
            std::deque<Packet>::iterator FindBestPacket(uint32_t desired_duration);
            std::deque<Packet>::iterator FindExactMatch(uint32_t desired_duration);
            std::deque<Packet>::iterator FindOverlapMatch(uint32_t desired_duration);
            std::deque<Packet>::iterator FindFuzzyMatch(uint32_t desired_duration);
            std::deque<Packet>::iterator FindBestPartialFit(uint32_t desired_duration);

        private:
            // === Packet Consumption ===
            void ConsumePacket(Packet& packet, std::deque<Packet>::iterator remove_packet, uint32_t desired_duration);
            void ConcealPacketLoss(Packet& packet, uint32_t desired_duration);
            void Reset();

        private:
            // === Internal State ===
            std::deque<Packet> buffer_;
            uint32_t next_playout_timestamp_ = 0;
            uint32_t last_returned_timestamp_ = 0;
            uint32_t next_retrieval_deadline_ = 0;
            int app_buffered_duration_ = 0;
            int conceal_unit_duration_ = 0;
            bool is_reset_ = true;
            int interpolation_duration_ = 0;
            int consecutive_lost_packets_count_ = 0;
            uint16_t last_returned_sequence_number_ = 0;
            int arrival_tolerance_ts_ = 0;
            DelayEstimator delay_estimator_;
            std::unique_ptr<PlcHandler> concealer_;
        };
    }
}

#endif // JITTER_BUFFER_H
