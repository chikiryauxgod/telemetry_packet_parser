#include "telemetry/telemetry_service.hpp"

namespace telemetry {

void TelemetryService::process_byte(std::uint8_t byte) {
    const auto frame = _parser.push_byte(byte);
    if (!frame.has_value()) {
        return;
    }

    const auto decoded_value = _decoder.decode(*frame);
    if (!decoded_value.has_value()) {
        return;
    }

    _store.update(*decoded_value);
}

const TelemetryStore& TelemetryService::store() const {
    return _store;
}

}  // namespace telemetry
