#include "telemetry/telemetry_store.hpp"

#include <optional>
#include <variant>

#include <gtest/gtest.h>

namespace {

telemetry::DecodedSensorValue make_temperature(std::int16_t value) {
    return telemetry::DecodedSensorValue {
        telemetry::SensorType::Temperature,
        telemetry::TemperatureValue {value},
    };
}

telemetry::DecodedSensorValue make_fuel_level(std::uint16_t value) {
    return telemetry::DecodedSensorValue {
        telemetry::SensorType::FuelLevel,
        telemetry::FuelLevelValue {value},
    };
}

telemetry::DecodedSensorValue make_door_state(bool open) {
    return telemetry::DecodedSensorValue {
        telemetry::SensorType::DoorState,
        telemetry::DoorStateValue {open},
    };
}

}  // namespace

TEST(TelemetryStoreTest, EmptyByDefault) {
    const telemetry::TelemetryStore store;

    EXPECT_FALSE(store.get_latest(telemetry::SensorType::Temperature).has_value());
    EXPECT_FALSE(store.get_latest(telemetry::SensorType::FuelLevel).has_value());
    EXPECT_FALSE(store.get_latest(telemetry::SensorType::DoorState).has_value());
}

TEST(TelemetryStoreTest, StoreTemperature) {
    telemetry::TelemetryStore store;

    store.update(make_temperature(235));

    const auto value = store.get_latest(telemetry::SensorType::Temperature);

    ASSERT_TRUE(value.has_value());
    const auto temperature = std::get<telemetry::TemperatureValue>(*value);
    EXPECT_EQ(temperature.temperature_tenth_part, 235);
}

TEST(TelemetryStoreTest, StoreFuelLevel) {
    telemetry::TelemetryStore store;

    store.update(make_fuel_level(1500));

    const auto value = store.get_latest(telemetry::SensorType::FuelLevel);

    ASSERT_TRUE(value.has_value());
    const auto fuel_level = std::get<telemetry::FuelLevelValue>(*value);
    EXPECT_EQ(fuel_level.milliliters, 1500);
}

TEST(TelemetryStoreTest, StoreDoorState) {
    telemetry::TelemetryStore store;

    store.update(make_door_state(true));

    const auto value = store.get_latest(telemetry::SensorType::DoorState);

    ASSERT_TRUE(value.has_value());
    const auto door_state = std::get<telemetry::DoorStateValue>(*value);
    EXPECT_TRUE(door_state.open);
}

TEST(TelemetryStoreTest, ReplaceSameType) {
    telemetry::TelemetryStore store;

    store.update(make_temperature(100));
    store.update(make_temperature(250));

    const auto value = store.get_latest(telemetry::SensorType::Temperature);

    ASSERT_TRUE(value.has_value());
    const auto temperature = std::get<telemetry::TemperatureValue>(*value);
    EXPECT_EQ(temperature.temperature_tenth_part, 250);
}

TEST(TelemetryStoreTest, KeepOtherTypes) {
    telemetry::TelemetryStore store;

    store.update(make_temperature(220));
    store.update(make_fuel_level(700));
    store.update(make_door_state(false));
    store.update(make_temperature(230));

    const auto temperature_value = store.get_latest(telemetry::SensorType::Temperature);
    const auto fuel_level_value = store.get_latest(telemetry::SensorType::FuelLevel);
    const auto door_state_value = store.get_latest(telemetry::SensorType::DoorState);

    ASSERT_TRUE(temperature_value.has_value());
    ASSERT_TRUE(fuel_level_value.has_value());
    ASSERT_TRUE(door_state_value.has_value());

    EXPECT_EQ(std::get<telemetry::TemperatureValue>(*temperature_value).temperature_tenth_part, 230);
    EXPECT_EQ(std::get<telemetry::FuelLevelValue>(*fuel_level_value).milliliters, 700);
    EXPECT_FALSE(std::get<telemetry::DoorStateValue>(*door_state_value).open);
}

TEST(TelemetryStoreTest, IgnoreMismatchedValue) {
    telemetry::TelemetryStore store;

    store.update(telemetry::DecodedSensorValue {
        telemetry::SensorType::Temperature,
        telemetry::FuelLevelValue {1200},
    });

    EXPECT_FALSE(store.get_latest(telemetry::SensorType::Temperature).has_value());
    EXPECT_FALSE(store.get_latest(telemetry::SensorType::FuelLevel).has_value());
}
