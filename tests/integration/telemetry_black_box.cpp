#include <iostream>

#include "telemetry/telemetry_service.hpp"
#include "utils/telemetry_util.hpp"

int main() {
    telemetry::TelemetryService service;
    telemetry::TelemetryEventCounters counters {};
    service.set_event_callback(telemetry::count_telemetry_event, &counters);

    if (!telemetry::process_hex_stream(std::cin, std::cerr, service)) {
        return 1;
    }

    telemetry::print_latest_values(std::cout, service.store());
    telemetry::print_event_counters(std::cout, counters);

    return 0;
}
