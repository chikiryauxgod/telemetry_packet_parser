#pragma once

#include <optional>

#include "telemetry/sensor_reading.hpp"

namespace telemetry {

class TelemetryStore {
public:
    void update(const DecodedSensorValue& value);
    std::optional<SensorValue> get_latest(SensorType type) const;

private:
    std::optional<TemperatureValue> _temperature;
    std::optional<FuelLevelValue> _fuel_level;
    std::optional<DoorStateValue> _door_state;
};

}  // namespace telemetry
