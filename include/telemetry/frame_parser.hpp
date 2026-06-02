#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

#include "telemetry/frame.hpp"

namespace telemetry {

inline constexpr std::size_t kMaxFrameDataSize = 1 + kMaxSensorDataSize;

class FrameParser {
public:
    std::optional<Frame> push_byte(std::uint8_t byte);
    void reset();

private:
    enum class State {
        WaitingForStart,
        WaitingForLength,
        ReadingData,
        WaitingForCRC,
    };

    void restart_from(std::uint8_t byte);
    std::optional<Frame> validate_frame(std::uint8_t received_crc);

    State _state {State::WaitingForStart};
    std::uint8_t _frame_data_length {};
    std::array<std::uint8_t, kMaxFrameDataSize> _frame_data {};
    std::size_t _frame_data_size {};
};

}  // namespace telemetry
