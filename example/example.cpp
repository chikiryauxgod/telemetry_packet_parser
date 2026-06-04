
#include <array>
#include <cstdint>
#include <iostream>

#include "telemetry/sensor_reading.hpp"
#include "telemetry/telemetry_service.hpp"
#include "utils/frame_bytes.hpp"
#include "utils/telemetry_util.hpp"

namespace {

void process_frame(telemetry::TelemetryService& service, const telemetry::utils::RawFrameBytes& frame) {
    for (std::size_t i = 0; i < frame.size; ++i) {
        service.process_byte(frame.bytes[i]);
    }
}

}  // namespace

int main() {
    telemetry::TelemetryService service;
    telemetry::TelemetryEventCounters counters {};
    service.set_event_callback(telemetry::count_telemetry_event, &counters);

    const auto temperature_frame = telemetry::utils::make_frame(
        static_cast<std::uint8_t>(telemetry::SensorType::Temperature),
        {0x11, 0x01},
        2
    );

    const auto fuel_frame = telemetry::utils::make_frame(
        static_cast<std::uint8_t>(telemetry::SensorType::FuelLevel),
        {0x6F, 0x1A},
        2
    );

    const auto door_frame = telemetry::utils::make_frame(
        static_cast<std::uint8_t>(telemetry::SensorType::DoorState),
        {0x01, 0x00},
        1
    );

    auto broken_temperature_frame = telemetry::utils::make_frame(
        static_cast<std::uint8_t>(telemetry::SensorType::Temperature),
        {0x64, 0x00},
        2
    );

    broken_temperature_frame.bytes[broken_temperature_frame.size - 1] ^= 0x01U;

    for (auto byte : std::array<std::uint8_t, 3> {0x00, 0x55, 0x10}) {
        service.process_byte(byte);
    }

    process_frame(service, temperature_frame);
    process_frame(service, broken_temperature_frame);
    process_frame(service, fuel_frame);
    process_frame(service, door_frame);

    telemetry::print_latest_values(std::cout, service.store());
    telemetry::print_event_counters(std::cout, counters);

    return 0;
}
