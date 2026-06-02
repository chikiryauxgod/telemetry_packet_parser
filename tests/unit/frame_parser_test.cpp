#include "telemetry/frame_parser.hpp"

#include <array>
#include <cstdint>
#include <optional>

#include <gtest/gtest.h>

#include "telemetry/crc8.hpp"

namespace {

constexpr std::size_t kMaxRawFrameSize = 1 + 1 + telemetry::kMaxFrameDataSize + 1;

struct TestFrameBytes {
    std::array<std::uint8_t, kMaxRawFrameSize> bytes {};
    std::size_t size {};
};

TestFrameBytes make_frame(
    std::uint8_t type,
    std::array<std::uint8_t, telemetry::kMaxSensorDataSize> data,
    std::size_t data_size) {

    TestFrameBytes frame{};
    frame.bytes[0] = telemetry::kStartByte;
    frame.bytes[1] = static_cast<std::uint8_t>(1U + data_size);
    frame.bytes[2] = type;

    for (std::size_t i = 0; i < data_size; ++i) {
        frame.bytes[3 + i] = data[i];
    }

    frame.size = 1 + 1 + 1 + data_size + 1;
    frame.bytes[frame.size - 1] = telemetry::calculate_crc8(frame.bytes.data() + 1, frame.size - 2);

    return frame;
}

}  // namespace

TEST(FrameParserTest, ParseValidDoorFrame) {
    
    telemetry::FrameParser parser;
    const auto bytes = make_frame(0x03, {0x01, 0x00}, 1);

    std::optional<telemetry::Frame> parsed;
    for (std::size_t i = 0; i < bytes.size; ++i) {
        auto frame = parser.push_byte(bytes.bytes[i]);

        if (frame.has_value()) {
            parsed = frame;
        }
    }

    ASSERT_TRUE(parsed.has_value());
    EXPECT_EQ(parsed->type, 0x03);
    EXPECT_EQ(parsed->data_size, 1U);
    EXPECT_EQ(parsed->data[0], 0x01);
}

TEST(FrameParserTest, IgnoreNoiseBeforeFrame) {

    telemetry::FrameParser parser;
    const auto frame = make_frame(0x03, {0x00, 0x00}, 1);
    constexpr std::array<std::uint8_t, 4> noise {0x00, 0x11, 0xAA, 0x55};
    std::optional<telemetry::Frame> parsed;

    for (auto byte : noise) {
        auto result = parser.push_byte(byte);

        if (result.has_value()) {
            parsed = result;
        }
    }

    for (std::size_t i = 0; i < frame.size; ++i) {
        auto result = parser.push_byte(frame.bytes[i]);

        if (result.has_value()) {
            parsed = result;
        }
    }

    ASSERT_TRUE(parsed.has_value());
    EXPECT_EQ(parsed->type, 0x03);
    EXPECT_EQ(parsed->data_size, 1U);
    EXPECT_EQ(parsed->data[0], 0x00);
}

TEST(FrameParserTest, SkipFrameWithInvalidCRC) {

    telemetry::FrameParser parser;
    auto bytes = make_frame(0x03, {0x01, 0x00}, 1);
    bytes.bytes[bytes.size - 1] ^= 0x01U;

    for (std::size_t i = 0; i < bytes.size; ++i) {
        EXPECT_FALSE(parser.push_byte(bytes.bytes[i]).has_value());
    }
}

TEST(FrameParserTest, KeepUnknownTypeAsParsedFrame) {

    telemetry::FrameParser parser;
    const auto bytes = make_frame(0x7F, {0x10, 0x20}, 2);

    std::optional<telemetry::Frame> parsed;
    for (std::size_t i = 0; i < bytes.size; ++i) {
        auto result = parser.push_byte(bytes.bytes[i]);

        if (result.has_value()) {
            parsed = result;
        }
    }

    ASSERT_TRUE(parsed.has_value());
    EXPECT_EQ(parsed->type, 0x7F);
    EXPECT_EQ(parsed->data_size, 2U);
    EXPECT_EQ(parsed->data[0], 0x10);
    EXPECT_EQ(parsed->data[1], 0x20);
}

TEST(FrameParserTest, DropFrameWithTooLargeLength) {

    telemetry::FrameParser parser;
    constexpr std::array<std::uint8_t, 6> bytes{
        telemetry::kStartByte,
        static_cast<std::uint8_t>(telemetry::kMaxFrameDataSize + 1U),
        0x01,
        0x02,
        0x03,
        0x04,
    };

    for (auto byte : bytes) {
        EXPECT_FALSE(parser.push_byte(byte).has_value());
    }
}

TEST(FrameParserTest, ParsesMultipleFramesFromByteRange) {

    telemetry::FrameParser parser;
    const auto first = make_frame(0x03, {0x00, 0x00}, 1);
    const auto second = make_frame(0x02, {0x34, 0x12}, 2);

    std::array<telemetry::Frame, 2> parsed{};
    std::size_t parsed_size = 0;

    for (std::size_t i = 0; i < first.size; ++i) {
        auto frame = parser.push_byte(first.bytes[i]);

        if (frame.has_value()) {
            parsed[parsed_size] = *frame;
            ++parsed_size;
        }
    }

    for (std::size_t i = 0; i < second.size; ++i) {
        auto frame = parser.push_byte(second.bytes[i]);

        if (frame.has_value()) {
            parsed[parsed_size] = *frame;
            ++parsed_size;
        }
    }

    ASSERT_EQ(parsed_size, 2U);
    EXPECT_EQ(parsed[0].type, 0x03);
    EXPECT_EQ(parsed[0].data_size, 1U);
    EXPECT_EQ(parsed[0].data[0], 0x00);

    EXPECT_EQ(parsed[1].type, 0x02);
    EXPECT_EQ(parsed[1].data_size, 2U);
    EXPECT_EQ(parsed[1].data[0], 0x34);
    EXPECT_EQ(parsed[1].data[1], 0x12);
}
