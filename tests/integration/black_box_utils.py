import os
import subprocess
from pathlib import Path


TEMPERATURE = 0x01
FUEL_LEVEL = 0x02
DOOR_STATE = 0x03


def validate_byte(value):
    if value < 0 or value > 0xFF:
        raise ValueError(f"{value} is outside byte range 0..255")


def crc8(data):
    for byte in data:
        validate_byte(byte)

    crc = 0x00
    for byte in data:
        crc ^= byte
        for _ in range(8):
            if crc & 0x80:
                crc = ((crc << 1) ^ 0x07) & 0xFF
            else:
                crc = (crc << 1) & 0xFF
    return crc


def make_frame(sensor_type, data):
    validate_byte(sensor_type)
    for byte in data:
        validate_byte(byte)

    length = 1 + len(data)
    validate_byte(length)

    body = [length, sensor_type, *data]
    return [0xAA, *body, crc8(body)]


def int16_little_endian(value):
    if value < -32768 or value > 32767:
        raise ValueError(f"{value} is outside int16 range -32768..32767")

    raw_value = value & 0xFFFF
    return [raw_value & 0xFF, raw_value >> 8]


def uint16_little_endian(value):
    if value < 0 or value > 65535:
        raise ValueError(f"{value} is outside uint16 range 0..65535")

    return [value & 0xFF, value >> 8]


def to_hex_stream(data):
    for byte in data:
        validate_byte(byte)

    return " ".join(f"{byte:02X}" for byte in data)


def black_box_path():
    project_root = Path(__file__).resolve().parents[2]
    path = Path(
        os.environ.get(
            "TELEMETRY_BLACK_BOX",
            project_root / "build" / "telemetry_black_box",
        )
    )

    if not path.exists():
        raise FileNotFoundError(
            f"{path} does not exist. Build the project before running integration tests."
        )

    return path


def run_black_box(input_bytes):
    return subprocess.run(
        [str(black_box_path())],
        input=to_hex_stream(input_bytes),
        check=True,
        text=True,
        capture_output=True,
    )


def run_black_box_lines(input_bytes):
    return run_black_box(input_bytes).stdout.splitlines()
