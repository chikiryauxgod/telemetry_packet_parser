#pragma once

#include <cstdint>
#include <variant>

namespace telemetry {

enum class SensorType : std::uint8_t {
    Temperature = 0x01,
    FuelLevel = 0x02,
    DoorState = 0x03,
};

struct TemperatureValue {
    std::int16_t temperature_tenth_part {};
};

struct FuelLevelValue {
    std::uint16_t milliliters {};
};

struct DoorStateValue {
    bool open {};
};

using SensorValue = std::variant<TemperatureValue, FuelLevelValue, DoorStateValue>;

struct DecodedSensorValue {
    SensorType type {};
    SensorValue value;
};

}  // namespace telemetry
