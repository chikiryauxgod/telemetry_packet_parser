#include "telemetry/sensor_value_decoder.hpp"

#include <cstdint>

namespace telemetry {

namespace {

constexpr std::size_t kU16Size = 2;
constexpr std::size_t kDoorStateSize = 1;

std::uint16_t read_uint16_little_endian(const Frame& frame) {
    return static_cast<std::uint16_t>(frame.data[0]) |
           static_cast<std::uint16_t>(static_cast<std::uint16_t>(frame.data[1]) << 8U);
}

std::int16_t read_int16_little_endian(const Frame& frame) {
    const auto raw_value = read_uint16_little_endian(frame);

    if (raw_value <= 0x7FFFU) {
        return static_cast<std::int16_t>(raw_value);
    }

    return static_cast<std::int16_t>(static_cast<std::int32_t>(raw_value) - 0x10000);
}

}  // namespace

std::optional<DecodedSensorValue> SensorValueDecoder::decode(const Frame& frame) const {
    switch (frame.type) {
        case static_cast<std::uint8_t>(SensorType::Temperature):
            if (frame.data_size != kU16Size) {
                return std::nullopt;
            }

            return DecodedSensorValue {
                SensorType::Temperature,
                TemperatureValue {read_int16_little_endian(frame)},
            };

        case static_cast<std::uint8_t>(SensorType::FuelLevel):
            if (frame.data_size != kU16Size) {
                return std::nullopt;
            }

            return DecodedSensorValue {
                SensorType::FuelLevel,
                FuelLevelValue {read_uint16_little_endian(frame)},
            };

        case static_cast<std::uint8_t>(SensorType::DoorState):
            if (frame.data_size != kDoorStateSize || frame.data[0] > 1U) {
                return std::nullopt;
            }

            return DecodedSensorValue {
                SensorType::DoorState,
                DoorStateValue {frame.data[0] == 1U},
            };

        default:
            return std::nullopt;
    }
}

}  // namespace telemetry
