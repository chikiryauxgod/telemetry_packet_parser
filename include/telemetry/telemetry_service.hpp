#pragma once

#include "telemetry/frame_parser.hpp"
#include "telemetry/sensor_value_decoder.hpp"
#include "telemetry/telemetry_store.hpp"

namespace telemetry {

class TelemetryService {
public:
    void process_byte(std::uint8_t byte);
    const TelemetryStore& store() const;

private:
    FrameParser _parser;
    SensorValueDecoder _decoder;
    TelemetryStore _store;

};

}  // namespace telemetry
