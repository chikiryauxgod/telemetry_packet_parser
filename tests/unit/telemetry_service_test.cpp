#include "telemetry/telemetry_service.hpp"

#include <array>
#include <variant>

#include <gtest/gtest.h>

#include "telemetry/sensor_reading.hpp"
#include "utils/frame_bytes.hpp"

namespace {

struct EventCounters {
    std::uint32_t parsed_frames {};
    std::uint32_t updated_values {};
    std::uint32_t rejected_values {};
    std::uint8_t last_raw_type {};
};

void count_event(const telemetry::TelemetryEvent& event, void* context) {
    auto* counters = static_cast<EventCounters*>(context);
    counters->last_raw_type = event.raw_type;

    switch (event.type) {
        case telemetry::TelemetryEventType::FrameParsed:
            ++counters->parsed_frames;
            break;

        case telemetry::TelemetryEventType::SensorValueUpdated:
            ++counters->updated_values;
            break;

        case telemetry::TelemetryEventType::SensorValueRejected:
            ++counters->rejected_values;
            break;
    }
}

void process_frame(telemetry::TelemetryService& service, const telemetry::utils::RawFrameBytes& frame) {
    for (std::size_t i = 0; i < frame.size; ++i) {
        service.process_byte(frame.bytes[i]);
    }
}

}  // namespace

TEST(TelemetryServiceTest, StoreValidTemperatureFrame) {
    telemetry::TelemetryService service;
    const auto frame = telemetry::utils::make_frame(
        static_cast<std::uint8_t>(telemetry::SensorType::Temperature),
        {0x2C, 0x01},
        2
    );

    process_frame(service, frame);

    const auto value = service.store().get_latest(telemetry::SensorType::Temperature);

    ASSERT_TRUE(value.has_value());
    const auto temperature = std::get<telemetry::TemperatureValue>(*value);
    EXPECT_EQ(temperature.temperature_tenth_part, 300);
}

TEST(TelemetryServiceTest, StoreSeveralValues) {
    telemetry::TelemetryService service;
    const auto temperature_frame = telemetry::utils::make_frame(
        static_cast<std::uint8_t>(telemetry::SensorType::Temperature),
        {0x9C, 0xFF},
        2
    );
    const auto fuel_frame = telemetry::utils::make_frame(
        static_cast<std::uint8_t>(telemetry::SensorType::FuelLevel),
        {0x34, 0x12},
        2
    );
    const auto door_frame = telemetry::utils::make_frame(
        static_cast<std::uint8_t>(telemetry::SensorType::DoorState),
        {0x01, 0x00},
        1
    );

    process_frame(service, temperature_frame);
    process_frame(service, fuel_frame);
    process_frame(service, door_frame);

    const auto temperature_value = service.store().get_latest(telemetry::SensorType::Temperature);
    const auto fuel_value = service.store().get_latest(telemetry::SensorType::FuelLevel);
    const auto door_value = service.store().get_latest(telemetry::SensorType::DoorState);

    ASSERT_TRUE(temperature_value.has_value());
    ASSERT_TRUE(fuel_value.has_value());
    ASSERT_TRUE(door_value.has_value());

    EXPECT_EQ(std::get<telemetry::TemperatureValue>(*temperature_value).temperature_tenth_part, -100);
    EXPECT_EQ(std::get<telemetry::FuelLevelValue>(*fuel_value).milliliters, 0x1234);
    EXPECT_TRUE(std::get<telemetry::DoorStateValue>(*door_value).open);
}

TEST(TelemetryServiceTest, IgnoreInvalidCRC) {
    telemetry::TelemetryService service;
    auto frame = telemetry::utils::make_frame(
        static_cast<std::uint8_t>(telemetry::SensorType::Temperature),
        {0x2C, 0x01},
        2
    );
    frame.bytes[frame.size - 1] ^= 0x01U;

    process_frame(service, frame);

    EXPECT_FALSE(service.store().get_latest(telemetry::SensorType::Temperature).has_value());
}

TEST(TelemetryServiceTest, IgnoreUnknownSensorType) {
    telemetry::TelemetryService service;
    const auto frame = telemetry::utils::make_frame(0x7F, {0x10, 0x20}, 2);

    process_frame(service, frame);

    EXPECT_FALSE(service.store().get_latest(telemetry::SensorType::Temperature).has_value());
    EXPECT_FALSE(service.store().get_latest(telemetry::SensorType::FuelLevel).has_value());
    EXPECT_FALSE(service.store().get_latest(telemetry::SensorType::DoorState).has_value());
}

TEST(TelemetryServiceTest, HandleNoiseBeforeFrame) {
    telemetry::TelemetryService service;
    constexpr std::array<std::uint8_t, 4> noise {0x00, 0x10, 0xAA, 0x55};
    const auto frame = telemetry::utils::make_frame(
        static_cast<std::uint8_t>(telemetry::SensorType::DoorState),
        {0x00, 0x00},
        1
    );

    for (auto byte : noise) {
        service.process_byte(byte);
    }
    process_frame(service, frame);

    const auto value = service.store().get_latest(telemetry::SensorType::DoorState);

    ASSERT_TRUE(value.has_value());
    EXPECT_FALSE(std::get<telemetry::DoorStateValue>(*value).open);
}

TEST(TelemetryServiceTest, EmitEventsForUpdatedValue) {
    telemetry::TelemetryService service;
    EventCounters counters {};
    const auto frame = telemetry::utils::make_frame(
        static_cast<std::uint8_t>(telemetry::SensorType::FuelLevel),
        {0x34, 0x12},
        2
    );

    service.set_event_callback(count_event, &counters);
    process_frame(service, frame);

    EXPECT_EQ(counters.parsed_frames, 1U);
    EXPECT_EQ(counters.updated_values, 1U);
    EXPECT_EQ(counters.rejected_values, 0U);
    EXPECT_EQ(counters.last_raw_type, static_cast<std::uint8_t>(telemetry::SensorType::FuelLevel));
}

TEST(TelemetryServiceTest, EmitEventForRejectedValue) {
    telemetry::TelemetryService service;
    EventCounters counters {};
    const auto frame = telemetry::utils::make_frame(0x7F, {0x10, 0x20}, 2);

    service.set_event_callback(count_event, &counters);
    process_frame(service, frame);

    EXPECT_EQ(counters.parsed_frames, 1U);
    EXPECT_EQ(counters.updated_values, 0U);
    EXPECT_EQ(counters.rejected_values, 1U);
    EXPECT_EQ(counters.last_raw_type, 0x7F);
}

TEST(TelemetryServiceTest, WorkWithoutEventCallback) {
    telemetry::TelemetryService service;
    const auto frame = telemetry::utils::make_frame(
        static_cast<std::uint8_t>(telemetry::SensorType::DoorState),
        {0x01, 0x00},
        1
    );

    process_frame(service, frame);

    const auto value = service.store().get_latest(telemetry::SensorType::DoorState);

    ASSERT_TRUE(value.has_value());
    EXPECT_TRUE(std::get<telemetry::DoorStateValue>(*value).open);
}
