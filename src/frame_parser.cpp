#include "telemetry/frame_parser.hpp"

#include <algorithm>
#include <array>

#include "telemetry/crc8.hpp"

namespace telemetry {

std::optional<Frame> FrameParser::push_byte(std::uint8_t byte) {
    
    switch (_state) {
        case State::WaitingForStart:
            if (byte == kStartByte) {
                _state = State::WaitingForLength;
            }
            return std::nullopt;

        case State::WaitingForLength:
            if (byte == 0U || byte > kMaxFrameDataSize) {
                restart_from(byte);
                return std::nullopt;
            }

            _frame_data_length = byte;
            _frame_data_size = 0;
            _state = State::ReadingData;
            return std::nullopt;

        case State::ReadingData:
            _frame_data[_frame_data_size] = byte;
            ++_frame_data_size;

            if (_frame_data_size == _frame_data_length) {
                _state = State::WaitingForCRC;
            }
            return std::nullopt;

        case State::WaitingForCRC: {
            auto frame = validate_frame(byte);
            reset();

            if (!frame.has_value()) {
                restart_from(byte);
            }

            return frame;
        }
    }

    return std::nullopt;
}

void FrameParser::reset() {
    _state = State::WaitingForStart;
    _frame_data_length = 0;
    _frame_data_size = 0;
    _frame_data.fill(0);
}

void FrameParser::restart_from(std::uint8_t byte) {

    reset();
    if (byte == kStartByte) {
        _state = State::WaitingForLength;
    }
}

std::optional<Frame> FrameParser::validate_frame(std::uint8_t received_crc) {

    std::array<std::uint8_t, 1 + kMaxFrameDataSize> crc_data {};
    crc_data[0] = _frame_data_length;
    std::copy_n(_frame_data.begin(), _frame_data_size, crc_data.begin() + 1);

    const auto expected_crc = calculate_crc8(crc_data.data(), _frame_data_size + 1);

    if (expected_crc != received_crc) {
        return std::nullopt;
    }

    Frame frame {};
    frame.type = _frame_data[0];
    frame.data_size = _frame_data_size - 1;
    std::copy_n(_frame_data.begin() + 1, frame.data_size, frame.data.begin());

    return frame;
}

}  // namespace telemetry
