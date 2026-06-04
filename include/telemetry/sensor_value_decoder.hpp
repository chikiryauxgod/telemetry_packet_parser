#pragma once

#include <optional>

#include "telemetry/frame.hpp"
#include "telemetry/sensor_reading.hpp"

namespace telemetry {

class SensorValueDecoder {
public:
    std::optional<DecodedSensorValue> decode(const Frame& frame) const;
};

}  // namespace telemetry
