#include "telemetry/crc8.hpp"

#include <array>
#include <cstdint>

#include <gtest/gtest.h>

TEST(Crc8Test, EmptyBufferReturnsInitialValue) {
    EXPECT_EQ(telemetry::calculate_crc8(nullptr, 0), telemetry::kCRC8InitialValue);
}

TEST(Crc8Test, MatchesStandardCheckVector) {
    
    constexpr std::array<std::uint8_t, 9> data {
        '1', '2', '3', '4', '5', '6', '7', '8', '9',
    };

    EXPECT_EQ(telemetry::calculate_crc8(data.data(), data.size()), 0xF4);
}

TEST(Crc8Test, CalculatesCrcOverLengthTypeAndDataOnly) {

    constexpr std::array<std::uint8_t, 3> length_type_data {
        0x02,  // LEN
        0x03,  // TYPE
        0x01,  // DATA
    };

    EXPECT_EQ(
        telemetry::calculate_crc8(length_type_data.data(), length_type_data.size()),
        0xEE
    );
}
