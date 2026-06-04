#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "telemetry/crc8.hpp"
#include "telemetry/frame.hpp"
#include "telemetry/frame_parser.hpp"

namespace telemetry::test {

inline constexpr std::size_t kMaxRawFrameSize = 1 + 1 + kMaxFrameDataSize + 1;

struct TestFrameBytes {
    std::array<std::uint8_t, kMaxRawFrameSize> bytes {};
    std::size_t size {};
};

inline TestFrameBytes make_frame(
    std::uint8_t type,
    std::array<std::uint8_t, kMaxSensorDataSize> data,
    std::size_t data_size
) {
    TestFrameBytes frame {};
    frame.bytes[0] = kStartByte;
    frame.bytes[1] = static_cast<std::uint8_t>(1U + data_size);
    frame.bytes[2] = type;

    for (std::size_t i = 0; i < data_size; ++i) {
        frame.bytes[3 + i] = data[i];
    }

    frame.size = 1 + 1 + 1 + data_size + 1;
    frame.bytes[frame.size - 1] = calculate_crc8(frame.bytes.data() + 1, frame.size - 2);

    return frame;
}

}  // namespace telemetry::test
