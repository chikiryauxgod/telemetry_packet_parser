#include "telemetry/telemetry_store.hpp"

#include <variant>

namespace telemetry {

void TelemetryStore::update(const DecodedSensorValue& value) {
    switch (value.type) {
        case SensorType::Temperature:
            if (const auto* temperature = std::get_if<TemperatureValue>(&value.value)) {
                _temperature = *temperature;
            }
            break;

        case SensorType::FuelLevel:
            if (const auto* fuel_level = std::get_if<FuelLevelValue>(&value.value)) {
                _fuel_level = *fuel_level;
            }
            break;

        case SensorType::DoorState:
            if (const auto* door_state = std::get_if<DoorStateValue>(&value.value)) {
                _door_state = *door_state;
            }
            break;
    }
}

std::optional<SensorValue> TelemetryStore::get_latest(SensorType type) const {
    switch (type) {
        case SensorType::Temperature:
            if (_temperature.has_value()) {
                return SensorValue {_temperature.value()};
            }
            break;

        case SensorType::FuelLevel:
            if (_fuel_level.has_value()) {
                return SensorValue {_fuel_level.value()};
            }
            break;

        case SensorType::DoorState:
            if (_door_state.has_value()) {
                return SensorValue {_door_state.value()};
            }
            break;
    }

    return std::nullopt;
}

}  // namespace telemetry
