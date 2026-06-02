#pragma once

#include <cstddef>
#include <cstdint>

namespace telemetry {

inline constexpr std::uint8_t kCRC8InitialValue = 0x00;
inline constexpr std::uint8_t kCRC8Polynomial = 0x07;

std::uint8_t calculate_crc8(const std::uint8_t* data, std::size_t length);

}  // namespace telemetry
