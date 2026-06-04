
#include <array>
#include <cstdint>
#include <iostream>
#include <optional>
#include <variant>

#include "telemetry/sensor_reading.hpp"
#include "telemetry/telemetry_service.hpp"
#include "utils/frame_bytes.hpp"

namespace {

void process_frame(telemetry::TelemetryService& service, const telemetry::utils::RawFrameBytes& frame) {
    for (std::size_t i = 0; i < frame.size; ++i) {
        service.process_byte(frame.bytes[i]);
    }
}

void print_temperature(const std::optional<telemetry::SensorValue>& value) {
    std::cout << "temperature: ";
    if (!value.has_value()) {
        std::cout << "n/a\n";
        return;
    }

    const auto* temperature = std::get_if<telemetry::TemperatureValue>(&*value);
    if (temperature == nullptr) {
        std::cout << "n/a\n";
        return;
    }

    std::cout << temperature->temperature_tenth_part << " tenth parth degrees Celsium\n";
}

void print_fuel_level(const std::optional<telemetry::SensorValue>& value) {
    std::cout << "fuel_level: ";
    if (!value.has_value()) {
        std::cout << "n/a\n";
        return;
    }

    const auto* fuel_level = std::get_if<telemetry::FuelLevelValue>(&*value);
    if (fuel_level == nullptr) {
        std::cout << "n/a\n";
        return;
    }

    std::cout << fuel_level->milliliters << " ml\n";
}

void print_door_state(const std::optional<telemetry::SensorValue>& value) {
    std::cout << "door: ";
    if (!value.has_value()) {
        std::cout << "n/a\n";
        return;
    }

    const auto* door_state = std::get_if<telemetry::DoorStateValue>(&*value);
    if (door_state == nullptr) {
        std::cout << "n/a\n";
        return;
    }

    std::cout << (door_state->open ? "open" : "closed") << '\n';
}

}  // namespace

int main() {
    telemetry::TelemetryService service;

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

    print_temperature(service.store().get_latest(telemetry::SensorType::Temperature));
    print_fuel_level(service.store().get_latest(telemetry::SensorType::FuelLevel));
    print_door_state(service.store().get_latest(telemetry::SensorType::DoorState));

    return 0;
}
