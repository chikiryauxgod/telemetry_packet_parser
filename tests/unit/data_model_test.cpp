#include "telemetry/frame.hpp"
#include "telemetry/sensor_reading.hpp"

#include <cstdint>
#include <variant>

#include <gtest/gtest.h>

TEST(DataModelTest, FrameContainsTypeAndData) {

    const telemetry::Frame frame {
        0x7F,
        {0x01, 0x02},
        2,
    };

    EXPECT_EQ(frame.type, 0x7F);
    EXPECT_EQ(frame.data_size, 2U);
    EXPECT_EQ(frame.data[0], 0x01);
    EXPECT_EQ(frame.data[1], 0x02);
}

TEST(DataModelTest, KnowSensorTypesHaveExpectedValues) {

    EXPECT_EQ(static_cast<std::uint8_t>(telemetry::SensorType::Temperature), 0x01);
    EXPECT_EQ(static_cast<std::uint8_t>(telemetry::SensorType::FuelLevel), 0x02);
    EXPECT_EQ(static_cast<std::uint8_t>(telemetry::SensorType::DoorState), 0x03);
}

TEST(DataModelTest, SensorValueVariantHoldsCorrectType) {

    telemetry::SensorValue value = telemetry::TemperatureValue {-125};
    EXPECT_TRUE(std::holds_alternative<telemetry::TemperatureValue>(value));

    value = telemetry::FuelLevelValue {1500};
    EXPECT_TRUE(std::holds_alternative<telemetry::FuelLevelValue>(value));

    value = telemetry::DoorStateValue {true};
    EXPECT_TRUE(std::holds_alternative<telemetry::DoorStateValue>(value));
}
