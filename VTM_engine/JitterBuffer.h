#ifndef JITTER_BUFFER_H
#define JITTER_BUFFER_H
#include "TimingHistory.h"   
#include <deque>
#include <array>
#include <memory>
#include "Rtp.h" 
#include "PlcHandler.h"

namespace VTM
{
    namespace packetHandler
    {
		class JitterBuffer
		{
		public:
			static constexpr size_t TOP_DELAY = 40;
			static constexpr int DEFAULT_MAX_LATE_RATE = 4;
			static constexpr size_t TIMING_HISTORY_COUNT = 3;
			static constexpr int LOST_PACKETS_THRESHOLD = 20;
			static constexpr int DEFAULT_MARGIN = 0;
			static constexpr int DEFAULT_TRADEOFF = 32000;
			static constexpr int PENALTY = 4;

			struct JitterBufferPacket
			{
				std::shared_ptr<std::vector<uint8_t>> data = nullptr;
				uint32_t timestamp = 0;
				uint16_t sequence_number = 0;
				uint32_t duration = 0;
				std::shared_ptr<PacketParser::RtpPacket> rtp_obj = nullptr;
				uint32_t arrival = 0;

				JitterBufferPacket() = default;
				JitterBufferPacket(const std::shared_ptr<std::vector<uint8_t>>& data, const std::shared_ptr<PacketParser::RtpPacket>& packet)
					:data(data), timestamp(packet->timestamp()), sequence_number(packet->sequence_number()),
					duration(packet->duration()), rtp_obj(packet) { }
			};

			enum StatusType :uint8_t
			{
				JITTER_BUFFER_MISSING,
				JITTER_BUFFER_INSERTION,
				JITTER_BUFFER_OK,
				JITTER_BUFFER_TOO_OLD,
				JITTER_BUFFER_DUPLICATE,
				JITTER_BUFFER_EMPTY
			};

			JitterBuffer(int = 160);
			~JitterBuffer() = default;
			StatusType push(std::shared_ptr<std::vector<uint8_t>>, std::shared_ptr<PacketParser::RtpPacket>);
			StatusType pop(JitterBufferPacket&, uint32_t);
			void advance_time();
			void set_remaining_duration(int);
			void adapt_buffer(uint32_t);

			void set_max_late_rate(int);
			void set_buffer_steps(int);
			void set_arrival_tolerance(int);
			size_t get_available_packet_count() const;
			void set_concealer(uint32_t, std::string_view);

			uint32_t next_playout_timestamp() const { return m_nextPlayoutTimestamp; }
			uint32_t last_returned_timestamp() const { return m_lastReturnedTimestamp; }
			uint32_t next_retrieval_deadline() const { return m_nextRetrievalDeadline; }
			int application_buffered_time() const { return m_applicationBufferedTime; }
			int delay_adjustment_step() const { return m_delayAdjustmentStep; }
			int concealment_unit_size() const { return m_concealmentUnitSize; }
			bool is_reset_pending() const { return m_isResetPending; }
			int interpolation_requested() const { return m_interpolationRequested; }
			int late_packet_window_duration() const { return m_latePacketWindowDuration; }
			int late_packet_subwindow_duration() const { return m_latePacketSubwindowDuration; }
			int maximum_late_packet_rate() const { return m_maximumLatePacketRate; }
			int latency_tradeoff() const { return m_latencyTradeoff; }
			int consecutive_lost_packets_count() const { return m_consecutiveLostPacketsCount; }
			uint16_t last_returned_sequence_number() const { return m_lastReturnedSequenceNumber; }
			int arrival_tolerance() const { return m_arrivalTolerance; }

			friend std::ostream& operator<<(std::ostream&, const JitterBuffer&);

		private:
			int16_t compute_optimal_delay();
			void update_timings(int);
			void shift_timings(int16_t);
			void update_delay();
			void clean_old_packets();
			bool find_duplicates(const JitterBufferPacket&) const;
			void align_playout_timestamp();
			void handle_interpolation_request(JitterBufferPacket&, uint32_t);
			std::deque<JitterBufferPacket>::iterator find_best_packet(uint32_t);
			std::deque<JitterBufferPacket>::iterator find_exact_match(uint32_t);
			std::deque<JitterBufferPacket>::iterator find_overlap_match(uint32_t);
			std::deque<JitterBufferPacket>::iterator find_fuzzy_match(uint32_t);
			std::deque<JitterBufferPacket>::iterator find_best_partial_fit(uint32_t);
			void process_selected_packet(JitterBufferPacket&, std::deque<JitterBufferPacket>::iterator, uint32_t);
			StatusType handle_packet_loss(JitterBufferPacket&, uint32_t);
			static int round_down(int, int);
			void reset();

			std::deque<JitterBufferPacket> m_buffer;
			uint32_t m_nextPlayoutTimestamp = 0; 
			uint32_t m_lastReturnedTimestamp = 0;
			uint32_t m_nextRetrievalDeadline = 0;
			int m_applicationBufferedTime = 0;
			int m_delayAdjustmentStep = 0;
			int m_concealmentUnitSize = 0;
			bool m_isResetPending = true;
			int m_interpolationRequested = 0;
			std::array<TimingHistory, TIMING_HISTORY_COUNT> m_internalTimingHistories;
			std::array<TimingHistory*, TIMING_HISTORY_COUNT> m_timingHistoriesPtrs;
			int m_latePacketWindowDuration = 0;
			int m_latePacketSubwindowDuration = 0;
			int m_maximumLatePacketRate = 0;
			int m_latencyTradeoff = 0;
			int m_consecutiveLostPacketsCount = 0;
			uint16_t m_lastReturnedSequenceNumber = 0;
			int m_arrivalTolerance = 0;
			std::unique_ptr<PlcHandler> m_concealer = nullptr;
		};
    }
}

#endif // JITTER_BUFFER_H
