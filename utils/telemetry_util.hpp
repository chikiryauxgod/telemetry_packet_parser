#pragma once

#include <cstdint>
#include <iostream>
#include <optional>
#include <string>
#include <variant>

#include "telemetry/sensor_reading.hpp"
#include "telemetry/telemetry_service.hpp"
#include "telemetry/telemetry_store.hpp"

namespace telemetry {

struct TelemetryEventCounters {
    std::uint32_t parsed_frames {};
    std::uint32_t updated_values {};
    std::uint32_t rejected_values {};
};

inline void count_telemetry_event(const TelemetryEvent& event, void* context) {
    auto* counters = static_cast<TelemetryEventCounters*>(context);

    switch (event.type) {
        case TelemetryEventType::FrameParsed:
            ++counters->parsed_frames;
            break;

        case TelemetryEventType::SensorValueUpdated:
            ++counters->updated_values;
            break;

        case TelemetryEventType::SensorValueRejected:
            ++counters->rejected_values;
            break;
    }
}

inline void print_temperature(std::ostream& output, const std::optional<SensorValue>& value) {
    output << "temperature: ";
    if (!value.has_value()) {
        output << "n/a\n";
        return;
    }

    const auto* temperature = std::get_if<TemperatureValue>(&*value);
    if (temperature == nullptr) {
        output << "n/a\n";
        return;
    }

    output << temperature->temperature_tenth_part << " tenth_part_celsius\n";
}

inline void print_fuel_level(std::ostream& output, const std::optional<SensorValue>& value) {
    output << "fuel_level: ";
    if (!value.has_value()) {
        output << "n/a\n";
        return;
    }

    const auto* fuel_level = std::get_if<FuelLevelValue>(&*value);
    if (fuel_level == nullptr) {
        output << "n/a\n";
        return;
    }

    output << fuel_level->milliliters << " ml\n";
}

inline void print_door_state(std::ostream& output, const std::optional<SensorValue>& value) {
    output << "door: ";
    if (!value.has_value()) {
        output << "n/a\n";
        return;
    }

    const auto* door_state = std::get_if<DoorStateValue>(&*value);
    if (door_state == nullptr) {
        output << "n/a\n";
        return;
    }

    output << (door_state->open ? "open" : "closed") << '\n';
}

inline void print_latest_values(std::ostream& output, const TelemetryStore& store) {
    print_temperature(output, store.get_latest(SensorType::Temperature));
    print_fuel_level(output, store.get_latest(SensorType::FuelLevel));
    print_door_state(output, store.get_latest(SensorType::DoorState));
}

inline void print_event_counters(std::ostream& output, const TelemetryEventCounters& counters) {
    output << "events.frame_parsed: " << counters.parsed_frames << '\n';
    output << "events.value_updated: " << counters.updated_values << '\n';
    output << "events.value_rejected: " << counters.rejected_values << '\n';
}

inline bool hex_digit_to_value(char digit, std::uint8_t& value) {
    if (digit >= '0' && digit <= '9') {
        value = static_cast<std::uint8_t>(digit - '0');
        return true;
    }

    if (digit >= 'a' && digit <= 'f') {
        value = static_cast<std::uint8_t>(digit - 'a' + 10);
        return true;
    }

    if (digit >= 'A' && digit <= 'F') {
        value = static_cast<std::uint8_t>(digit - 'A' + 10);
        return true;
    }

    return false;
}

inline bool parse_hex_byte(std::string token, std::uint8_t& byte) {
    if (token.size() > 2 && token[0] == '0' && (token[1] == 'x' || token[1] == 'X')) {
        token.erase(0, 2);
    }

    if (token.empty() || token.size() > 2) {
        return false;
    }

    std::uint8_t value = 0;
    for (char digit : token) {
        std::uint8_t nibble = 0;
        if (!hex_digit_to_value(digit, nibble)) {
            return false;
        }

        value = static_cast<std::uint8_t>((value << 4U) | nibble);
    }

    byte = value;
    return true;
}

inline bool process_hex_stream(
    std::istream& input,
    std::ostream& error_output,
    TelemetryService& service
) {
    std::string token;
    while (input >> token) {
        std::uint8_t byte = 0;
        if (!parse_hex_byte(token, byte)) {
            error_output << "invalid hex byte: " << token << '\n';
            return false;
        }

        service.process_byte(byte);
    }

    return true;
}

}  // namespace telemetry
