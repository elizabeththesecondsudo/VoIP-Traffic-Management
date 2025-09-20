#ifndef JITTER_BUFFER_H
#define JITTER_BUFFER_H

#include "DelayHistogram.h"   
#include <deque>
#include <array>
#include <memory>
#include "Rtp.h" 
#include "PlcHandler.h"
#include <optional>

namespace VTM
{
	namespace PacketHandler
	{
		class JitterBuffer
		{
		public:
			static constexpr size_t kTopDelay = 40;
			static constexpr size_t kTimingHistoryCount = DelayHistogram::kTimingHistoryCount;

			struct JitterBufferPacket
			{
				std::shared_ptr<std::vector<uint8_t>> data;
				uint32_t timestamp = 0;
				uint16_t sequence_number = 0;
				uint32_t duration = 0;
				std::unique_ptr<PacketParser::RtpPacket> rtp_obj;
				uint32_t arrival = 0;

				JitterBufferPacket() = default;
				JitterBufferPacket(const std::shared_ptr<std::vector<uint8_t>>& data, std::unique_ptr<PacketParser::RtpPacket> packet)
					:data(data), timestamp(packet->timestamp()), sequence_number(packet->sequence_number()),
					duration(packet->duration()), rtp_obj(std::move(packet)) 
				{

				}
			};

			JitterBuffer(int delay_step = 160) noexcept;
			~JitterBuffer() noexcept = default;
			void push(std::shared_ptr<std::vector<uint8_t>> data, std::unique_ptr<PacketParser::RtpPacket> rtp_obj);
			std::optional<JitterBufferPacket> pop(uint32_t desired_duration);
			void advance_time();
			void set_remaining_duration(int remaining);
			void set_max_late_rate(int max_late_rate) noexcept;
			void set_buffer_steps(int step) noexcept;
			void set_arrival_tolerance(int tolerance) noexcept;
			size_t get_available_packet_count() const noexcept;
			void set_concealer(uint32_t ssrc, const std::string& codec);

		private:
			int16_t compute_optimal_delay();
			void record_packet_timing(int timing);
			void adjust_all_timings(int16_t amount);
			void recalculate_delay();
			void clean_old_packets();
			bool is_duplicate_packet(const JitterBufferPacket& packet) const noexcept;
			void sync_playout_timestamp_to_oldest();
			void handle_interpolation_request(JitterBufferPacket& packet, uint32_t desired_duration);
			std::deque<JitterBuffer::JitterBufferPacket>::iterator find_best_packet(uint32_t desired_duration);
			std::deque<JitterBuffer::JitterBufferPacket>::iterator find_exact_match(uint32_t desired_duration);
			std::deque<JitterBuffer::JitterBufferPacket>::iterator find_overlap_match(uint32_t desired_duration);
			std::deque<JitterBuffer::JitterBufferPacket>::iterator find_fuzzy_match(uint32_t desired_duration);
			std::deque<JitterBuffer::JitterBufferPacket>::iterator find_best_partial_fit(uint32_t desired_duration);
			void consume_packet(JitterBufferPacket& packet, std::deque<JitterBuffer::JitterBufferPacket>::iterator remove_packet, uint32_t desired_duration);
			void conceal_packet_loss(JitterBufferPacket& packet, uint32_t desired_duration);
			void reset();

			std::deque<JitterBufferPacket> buffer_;
			uint32_t next_playout_timestamp_ = 0;
			uint32_t last_returned_timestamp_ = 0;
			uint32_t next_retrieval_deadline_ = 0;
			int app_buffered_duration_ = 0;
			int delay_step_size_ = 0;
			int conceal_unit_duration_ = 0;
			bool is_reset_= true;
			int interpolation_duration_ = 0;
			DelayHistogram delay_histogram_;
			int late_packet_window_duration_ = 0;
			int late_packet_subwindow_duration_ = 0;
			int latency_cost_factor_ = 0;
			int consecutive_lost_packets_count_ = 0;
			uint16_t last_returned_sequence_number_ = 0;
			int arrival_tolerance_ts_ = 0;
			std::unique_ptr<PlcHandler> concealer_;
		};
	}
}

#endif // !JITTER_BUFFER_H
