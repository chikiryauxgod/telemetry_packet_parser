#include "telemetry/sensor_value_decoder.hpp"

#include <cstdint>
#include <optional>
#include <variant>

#include <gtest/gtest.h>

namespace {

telemetry::Frame make_frame(
    std::uint8_t type,
    std::array<std::uint8_t, telemetry::kMaxSensorDataSize> data,
    std::size_t data_size
) {
    return telemetry::Frame {
        type,
        data,
        data_size,
    };
}

}  // namespace

TEST(SensorValueDecoderTest, DecodePositiveTemperatureValue) {

    const telemetry::SensorValueDecoder decoder;
    const auto frame = make_frame(
        static_cast<std::uint8_t>(telemetry::SensorType::Temperature),
        {0x2C, 0x01},
        2
    );

    const auto decoded = decoder.decode(frame);

    ASSERT_TRUE(decoded.has_value());
    EXPECT_EQ(decoded->type, telemetry::SensorType::Temperature);

    const auto value = std::get<telemetry::TemperatureValue>(decoded->value);
    EXPECT_EQ(value.temperature_tenth_part, 300);
}

TEST(SensorValueDecoderTest, DecodeNegativeTemperatureValue) {

    const telemetry::SensorValueDecoder decoder;
    const auto frame = make_frame(
        static_cast<std::uint8_t>(telemetry::SensorType::Temperature),
        {0x9C, 0xFF},
        2
    );

    const auto decoded = decoder.decode(frame);

    ASSERT_TRUE(decoded.has_value());
    EXPECT_EQ(decoded->type, telemetry::SensorType::Temperature);

    const auto value = std::get<telemetry::TemperatureValue>(decoded->value);
    EXPECT_EQ(value.temperature_tenth_part, -100);
}

TEST(SensorValueDecoderTest, DecodeFuelLevelValue) {

    const telemetry::SensorValueDecoder decoder;
    const auto frame = make_frame(
        static_cast<std::uint8_t>(telemetry::SensorType::FuelLevel),
        {0x34, 0x12},
        2
    );

    const auto decoded = decoder.decode(frame);

    ASSERT_TRUE(decoded.has_value());
    EXPECT_EQ(decoded->type, telemetry::SensorType::FuelLevel);

    const auto value = std::get<telemetry::FuelLevelValue>(decoded->value);
    EXPECT_EQ(value.milliliters, 0x1234);
}

TEST(SensorValueDecoderTest, DecodeClosedDoorStateValue) {

    const telemetry::SensorValueDecoder decoder;
    const auto frame = make_frame(
        static_cast<std::uint8_t>(telemetry::SensorType::DoorState),
        {0x00, 0x00},
        1
    );

    const auto decoded = decoder.decode(frame);

    ASSERT_TRUE(decoded.has_value());
    EXPECT_EQ(decoded->type, telemetry::SensorType::DoorState);

    const auto value = std::get<telemetry::DoorStateValue>(decoded->value);
    EXPECT_FALSE(value.open);
}

TEST(SensorValueDecoderTest, DecodeOpenedDoorStateValue) {

    const telemetry::SensorValueDecoder decoder;
    const auto frame = make_frame(
        static_cast<std::uint8_t>(telemetry::SensorType::DoorState),
        {0x01, 0x00},
        1
    );

    const auto decoded = decoder.decode(frame);

    ASSERT_TRUE(decoded.has_value());
    EXPECT_EQ(decoded->type, telemetry::SensorType::DoorState);

    const auto value = std::get<telemetry::DoorStateValue>(decoded->value);
    EXPECT_TRUE(value.open);
}

TEST(SensorValueDecoderTest, RejectUnknownSensorType) {

    const telemetry::SensorValueDecoder decoder;
    const auto frame = make_frame(0x7F, {0x10, 0x20}, 2);

    EXPECT_FALSE(decoder.decode(frame).has_value());
}

TEST(SensorValueDecoderTest, RejectTemperatureWithInvalidDataSize) {

    const telemetry::SensorValueDecoder decoder;
    const auto frame = make_frame(
        static_cast<std::uint8_t>(telemetry::SensorType::Temperature),
        {0x2C, 0x00},
        1
    );

    EXPECT_FALSE(decoder.decode(frame).has_value());
}

TEST(SensorValueDecoderTest, RejectFuelLevelWithInvalidDataSize) {

    const telemetry::SensorValueDecoder decoder;
    const auto frame = make_frame(
        static_cast<std::uint8_t>(telemetry::SensorType::FuelLevel),
        {0x34, 0x00},
        1
    );

    EXPECT_FALSE(decoder.decode(frame).has_value());
}

TEST(SensorValueDecoderTest, RejectDoorStateWithInvalidDataSize) {

    const telemetry::SensorValueDecoder decoder;
    const auto frame = make_frame(
        static_cast<std::uint8_t>(telemetry::SensorType::DoorState),
        {0x01, 0x00},
        2
    );

    EXPECT_FALSE(decoder.decode(frame).has_value());
}

TEST(SensorValueDecoderTest, RejectDoorStateWithInvalidValue) {
    
    const telemetry::SensorValueDecoder decoder;
    const auto frame = make_frame(
        static_cast<std::uint8_t>(telemetry::SensorType::DoorState),
        {0x02, 0x00},
        1
    );

    EXPECT_FALSE(decoder.decode(frame).has_value());
}
