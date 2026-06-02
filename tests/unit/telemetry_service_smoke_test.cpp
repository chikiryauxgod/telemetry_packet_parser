#include "telemetry/telemetry_service.hpp"

#include <gtest/gtest.h>

TEST(TelemetryServiceSmokeTest, CanBeConstructed) {
    const telemetry::TelemetryService service;

    SUCCEED();
}
