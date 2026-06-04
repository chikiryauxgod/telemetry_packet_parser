#include "telemetry/crc8.hpp"

namespace telemetry {

std::uint8_t calculate_crc8(const std::uint8_t* data, std::size_t length) {
    std::uint8_t crc = kCRC8InitialValue;

    for (std::size_t i = 0; i < length; ++i) {
        crc ^= data[i];

        for (std::uint8_t bit = 0; bit < 8U; ++bit) {
            if ((crc & 0x80U) != 0U) {
                crc = static_cast<std::uint8_t>((crc << 1U) ^ kCRC8Polynomial);
            } else {
                crc = static_cast<std::uint8_t>(crc << 1U);
            }
}
    }

    return crc;
}

}  // namespace telemetry
