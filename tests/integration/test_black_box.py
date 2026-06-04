import pytest

from black_box_utils import (
    DOOR_STATE,
    FUEL_LEVEL,
    TEMPERATURE,
    crc8,
    int16_little_endian,
    make_frame,
    run_black_box_lines,
    to_hex_stream,
    uint16_little_endian,
)


def test_black_box_reports_empty_state_without_input():
    assert run_black_box_lines([]) == [
        "temperature: n/a",
        "fuel_level: n/a",
        "door: n/a",
        "events.frame_parsed: 0",
        "events.value_updated: 0",
        "events.value_rejected: 0",
    ]


def test_black_box_reads_hex_bytes_from_stdin():
    stream = [
        0x00,
        0x55,
        *make_frame(TEMPERATURE, [0x2C, 0x01]),
        *make_frame(FUEL_LEVEL, [0x34, 0x12]),
        *make_frame(DOOR_STATE, [0x00]),
    ]

    assert run_black_box_lines(stream) == [
        "temperature: 300 tenth_part_celsius",
        "fuel_level: 4660 ml",
        "door: closed",
        "events.frame_parsed: 3",
        "events.value_updated: 3",
        "events.value_rejected: 0",
    ]


def test_black_box_ignores_bad_crc_and_reports_rejected_sensor_data():
    valid_temperature = make_frame(TEMPERATURE, [0x2C, 0x01])
    broken_temperature = make_frame(TEMPERATURE, [0x64, 0x00])
    broken_temperature[-1] ^= 0x01

    stream = [
        *valid_temperature,
        *broken_temperature,
        *make_frame(0x7F, [0x10, 0x20]),
        *make_frame(DOOR_STATE, [0x01]),
    ]

    assert run_black_box_lines(stream) == [
        "temperature: 300 tenth_part_celsius",
        "fuel_level: n/a",
        "door: open",
        "events.frame_parsed: 3",
        "events.value_updated: 2",
        "events.value_rejected: 1",
    ]


@pytest.mark.parametrize(
    ("raw_value", "expected_value"),
    [
        (-32768, "-32768"),
        (-32767, "-32767"),
        (-1, "-1"),
        (0, "0"),
        (1, "1"),
        (32766, "32766"),
        (32767, "32767"),
    ],
)
def test_black_box_decodes_temperature_boundaries(raw_value, expected_value):
    assert run_black_box_lines(
        make_frame(TEMPERATURE, int16_little_endian(raw_value))
    ) == [
        f"temperature: {expected_value} tenth_part_celsius",
        "fuel_level: n/a",
        "door: n/a",
        "events.frame_parsed: 1",
        "events.value_updated: 1",
        "events.value_rejected: 0",
    ]


@pytest.mark.parametrize("raw_value", [0, 1, 65534, 65535])
def test_black_box_decode_fuel_level_boundaries(raw_value):
    assert run_black_box_lines(
        make_frame(FUEL_LEVEL, uint16_little_endian(raw_value))
    ) == [
        "temperature: n/a",
        f"fuel_level: {raw_value} ml",
        "door: n/a",
        "events.frame_parsed: 1",
        "events.value_updated: 1",
        "events.value_rejected: 0",
    ]


@pytest.mark.parametrize(("raw_value", "expected_state"), [(0, "closed"), (1, "open")])
def test_black_box_decode_door_state_boundaries(raw_value, expected_state):
    assert run_black_box_lines(make_frame(DOOR_STATE, [raw_value])) == [
        "temperature: n/a",
        "fuel_level: n/a",
        f"door: {expected_state}",
        "events.frame_parsed: 1",
        "events.value_updated: 1",
        "events.value_rejected: 0",
    ]


@pytest.mark.parametrize("raw_value", [-32769, 32768])
def test_temperature_helper_rejects_values_outside_int16(raw_value):
    with pytest.raises(ValueError, match="outside int16 range"):
        int16_little_endian(raw_value)


@pytest.mark.parametrize("raw_value", [-1, 65536])
def test_fuel_level_helper_rejects_values_outside_uint16(raw_value):
    with pytest.raises(ValueError, match="outside uint16 range"):
        uint16_little_endian(raw_value)


@pytest.mark.parametrize(
    ("sensor_type", "data"),
    [
        (-1, [0x00]),
        (0x100, [0x00]),
        (TEMPERATURE, [-1]),
        (TEMPERATURE, [0x100]),
    ],
)
def test_frame_helper_rejects_values_outside_byte_range(sensor_type, data):
    with pytest.raises(ValueError, match="outside byte range"):
        make_frame(sensor_type, data)


def test_frame_helper_rejects_length_outside_byte_range():
    with pytest.raises(ValueError, match="outside byte range"):
        make_frame(TEMPERATURE, [0x00] * 0xFF)


@pytest.mark.parametrize("data", [[-1], [0x100]])
def test_crc_helper_rejects_values_outside_byte_range(data):
    with pytest.raises(ValueError, match="outside byte range"):
        crc8(data)


@pytest.mark.parametrize("data", [[-1], [0x100]])
def test_hex_stream_helper_rejects_values_outside_byte_range(data):
    with pytest.raises(ValueError, match="outside byte range"):
        to_hex_stream(data)


@pytest.mark.parametrize(
    ("sensor_type", "data"),
    [
        (TEMPERATURE, []),
        (TEMPERATURE, [0x00]),
        (FUEL_LEVEL, []),
        (FUEL_LEVEL, [0x00]),
        (DOOR_STATE, []),
        (DOOR_STATE, [0x02]),
        (DOOR_STATE, [0xFF]),
        (DOOR_STATE, [0x00, 0x00]),
        (0x00, [0x00]),
        (0x04, [0x00]),
        (0xFF, [0x00]),
    ],
)
def test_black_box_reject_values_outside_type_contract(sensor_type, data):
    assert run_black_box_lines(make_frame(sensor_type, data)) == [
        "temperature: n/a",
        "fuel_level: n/a",
        "door: n/a",
        "events.frame_parsed: 1",
        "events.value_updated: 0",
        "events.value_rejected: 1",
    ]


@pytest.mark.parametrize(
    ("sensor_type", "data"),
    [
        (TEMPERATURE, [0x00, 0x00, 0x00]),
        (FUEL_LEVEL, [0x00, 0x00, 0x00]),
    ],
)
def test_black_box_drops_frames_with_data_larger_than_frame_capacity(sensor_type, data):
    assert run_black_box_lines(make_frame(sensor_type, data)) == [
        "temperature: n/a",
        "fuel_level: n/a",
        "door: n/a",
        "events.frame_parsed: 0",
        "events.value_updated: 0",
        "events.value_rejected: 0",
    ]
