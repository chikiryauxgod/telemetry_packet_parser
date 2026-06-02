#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace telemetry {

inline constexpr std::uint8_t kStartByte = 0xAA;
inline constexpr std::size_t kMaxSensorDataSize = 2;

struct Frame {
    std::uint8_t type {};
    std::array<std::uint8_t, kMaxSensorDataSize> data {};
    std::size_t data_size {};
};

}  // namespace telemetry
