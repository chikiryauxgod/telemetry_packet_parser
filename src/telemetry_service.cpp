#include "telemetry/telemetry_service.hpp"

namespace telemetry {

void TelemetryService::process_byte(std::uint8_t byte) {
    const auto frame = _parser.push_byte(byte);
    if (!frame.has_value()) {
        return;
    }

    notify_event(TelemetryEvent {
        TelemetryEventType::FrameParsed,
        frame->type,
    });

    const auto decoded_value = _decoder.decode(*frame);
    if (!decoded_value.has_value()) {
        notify_event(TelemetryEvent {
            TelemetryEventType::SensorValueRejected,
            frame->type,
        });
        return;
    }

    _store.update(*decoded_value);
    notify_event(TelemetryEvent {
        TelemetryEventType::SensorValueUpdated,
        frame->type,
    });
}

const TelemetryStore& TelemetryService::store() const {
    return _store;
}

void TelemetryService::set_event_callback(TelemetryEventCallback callback, void* context) {
    _event_callback = callback;
    _event_context = context;
}

void TelemetryService::notify_event(TelemetryEvent event) const {
    if (_event_callback != nullptr) {
        _event_callback(event, _event_context);
    }
}

}  // namespace telemetry
