#pragma once

#include <cstdint>

#include "telemetry/frame_parser.hpp"
#include "telemetry/sensor_value_decoder.hpp"
#include "telemetry/telemetry_store.hpp"

namespace telemetry {

enum class TelemetryEventType {
    FrameParsed,
    SensorValueUpdated,
    SensorValueRejected,
};

struct TelemetryEvent {
    TelemetryEventType type {};
    std::uint8_t raw_type {};
};

using TelemetryEventCallback = void (*)(const TelemetryEvent& event, void* context);

class TelemetryService {
public:
    void process_byte(std::uint8_t byte);
    const TelemetryStore& store() const;
    void set_event_callback(TelemetryEventCallback callback, void* context);

private:
    void notify_event(TelemetryEvent event) const;

    FrameParser _parser;
    SensorValueDecoder _decoder;
    TelemetryStore _store;

    TelemetryEventCallback _event_callback {};
    void* _event_context {};
};

}  // namespace telemetry
