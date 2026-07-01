#!/usr/bin/env python3
"""Compare tadiran.cpp frames with SmartIR/Broadlink Tadiran fixtures."""

from __future__ import annotations

import argparse
import base64
import json
from dataclasses import dataclass
from typing import Iterable
from urllib.request import Request, urlopen


BROADLINK_UNIT_US = 269 / 8192 * 1000

HEADER_MARK = 8000
HEADER_SPACE = 4000
ONE_MARK = 1618
ONE_SPACE = 545
ZERO_MARK = 545
ZERO_SPACE = 1618
REPEAT_GAP_MARK = 1618
REPEAT_GAP_SPACE = 31000
FOOTER_MARK = 1618
FOOTER_SPACE = 1618

MODE_CODES = {
    "cool": 1,
    "heat": 2,
    "fan_only": 3,
    "dry": 4,
}

FAN_CODES = {
    "auto": 0,
    "low": 1,
    "medium": 2,
    "med": 2,
    "high": 3,
}

DEFAULT_CASES = [
    ("off", None, None),
    ("cool", 25, "auto"),
    ("cool", 18, "low"),
    ("cool", 20, "medium"),
    ("cool", 22, "high"),
    ("heat", 25, "auto"),
    ("heat", 26, "low"),
    ("heat", 28, "high"),
    ("heat", 30, "medium"),
]

DEFAULT_FIXTURE_SOURCE = "https://raw.githubusercontent.com/smartHomeHub/SmartIR/refs/heads/master/codes/climate/1341.json"


@dataclass(frozen=True)
class FixtureFrame:
    bytes_: list[int]
    pulses: list[int]
    frame_index: int


def decode_broadlink_base64(code: str) -> list[int]:
    packet = base64.b64decode(code)
    if len(packet) < 4 or packet[0] != 0x26:
        raise ValueError("expected a Broadlink IR packet starting with 0x26")

    pulses: list[int] = []
    i = 4
    while i < len(packet):
        value = packet[i]
        i += 1
        if value == 0:
            if i + 1 >= len(packet):
                break
            value = int.from_bytes(packet[i : i + 2], "big")
            i += 2
            if value == 0:
                break
        pulses.append(round(value * BROADLINK_UNIT_US))

    return pulses


def extract_fixture_frames(pulses: list[int]) -> list[FixtureFrame]:
    frames: list[FixtureFrame] = []
    for start in range(0, max(0, len(pulses) - 130)):
        if pulses[start] < 7000 or not 3000 < pulses[start + 1] < 5500:
            continue

        bits: list[int] = []
        for bit_index in range(64):
            mark = pulses[start + 2 + bit_index * 2]
            space = pulses[start + 3 + bit_index * 2]
            bits.append(1 if mark > space else 0)

        frame_bytes: list[int] = []
        for offset in range(0, 64, 8):
            byte = 0
            for bit_offset, bit in enumerate(bits[offset : offset + 8]):
                byte |= bit << bit_offset
            frame_bytes.append(byte)

        frames.append(
            FixtureFrame(
                bytes_=frame_bytes,
                pulses=pulses[start : start + 132],
                frame_index=start,
            )
        )
    return frames


def tadiran_cpp_bytes(mode: str, temperature: int | None, fan: str | None) -> list[int]:
    if mode == "off":
        return [0x01, 0x21, 0x30, 0x00, 0x00, 0xC1, 0x00, 0x14]

    if temperature is None or fan is None:
        raise ValueError("temperature and fan are required for non-off commands")

    temperature = max(16, min(30, round(temperature)))
    code = [
        0x01,
        (FAN_CODES[fan] << 4) | (MODE_CODES[mode] & 0x0F),
        2 * temperature,
        0x00,
        0x00,
        0x32 if mode == "heat" and FAN_CODES[fan] == 3 else 0x31,
        0x00,
        0x00,
    ]
    update_tadiran_cpp_checksum(code)
    return code


def update_tadiran_cpp_checksum(code: list[int]) -> None:
    summed = sum(code[:7])
    temperature = code[2] // 2
    fan = (code[1] & 0xF0) >> 4
    swing = (code[6] & 0xC0) != 0
    factor = 0x0F * (3 + temperature // 8) + fan * 0x0F + (0xB4 if swing else 0)
    code[7] = (summed - factor) & 0xFF


def tadiran_cpp_pulses(frame: Iterable[int]) -> list[int]:
    pulses: list[int] = []
    for repeat in range(2):
        pulses.extend([HEADER_MARK, HEADER_SPACE])
        for byte in frame:
            for bit_offset in range(8):
                bit = byte & (1 << bit_offset)
                pulses.extend([ONE_MARK, ONE_SPACE] if bit else [ZERO_MARK, ZERO_SPACE])
        if repeat == 0:
            pulses.extend([REPEAT_GAP_MARK, REPEAT_GAP_SPACE])
    pulses.extend([FOOTER_MARK, FOOTER_SPACE])
    return pulses


def get_fixture_code(
    commands: dict, mode: str, temperature: int | None, fan: str | None
) -> str | None:
    if mode == "off":
        return commands["off"]
    if fan == "medium":
        fan = "med"
    return commands.get(mode, {}).get(fan or "", {}).get(str(temperature))


def load_fixture(source: str) -> dict:
    if source.startswith(("http://", "https://")):
        request = Request(source, headers={"User-Agent": "tadiran-ir-compare/1.0"})
        with urlopen(request, timeout=20) as response:
            return json.load(response)

    with open(source) as file:
        return json.load(file)


def format_bytes(frame: Iterable[int]) -> str:
    return " ".join(f"{byte:02X}" for byte in frame)


def byte_diffs(expected: list[int], actual: list[int]) -> list[str]:
    diffs: list[str] = []
    for index, (left, right) in enumerate(zip(expected, actual)):
        if left != right:
            diffs.append(f"b{index}: cpp={left:02X} fixture={right:02X}")
    return diffs


def pulse_summary(cpp_pulses: list[int], fixture_pulses: list[int]) -> str:
    pairs = list(zip(cpp_pulses[:132], fixture_pulses[:132]))
    if not pairs:
        return "no comparable pulse data"

    avg_abs = sum(abs(cpp - fixture) for cpp, fixture in pairs) / len(pairs)
    max_abs = max(abs(cpp - fixture) for cpp, fixture in pairs)
    return f"first-frame pulse delta avg={avg_abs:.0f}us max={max_abs:.0f}us"


def compare_case(
    commands: dict, mode: str, temperature: int | None, fan: str | None
) -> None:
    label = "OFF" if mode == "off" else f"{mode} {temperature} {fan}"
    cpp_frame = tadiran_cpp_bytes(mode, temperature, fan)
    cpp_pulse_frame = tadiran_cpp_pulses(cpp_frame)
    fixture_code = get_fixture_code(commands, mode, temperature, fan)

    print(f"\n{label}")
    print(f"  tadiran.cpp: {format_bytes(cpp_frame)}")

    if fixture_code is None:
        print("  fixture:     missing in fixture source")
        return

    frames = extract_fixture_frames(decode_broadlink_base64(fixture_code))
    if not frames:
        print("  fixture:     no 8-byte Tadiran-like frame found")
        return

    fixture_frame = frames[0]
    print(f"  fixture:     {format_bytes(fixture_frame.bytes_)}")

    diffs = byte_diffs(cpp_frame, fixture_frame.bytes_)
    if diffs:
        print(f"  byte gaps:   {', '.join(diffs)}")
    else:
        print("  byte gaps:   none")
    print(f"  timing:      {pulse_summary(cpp_pulse_frame, fixture_frame.pulses)}")


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument(
        "fixture_source",
        nargs="?",
        help="Local JSON file or http(s) URL to a SmartIR fixture",
    )
    parser.add_argument(
        "--fixtures", help="Local JSON file or http(s) URL to a SmartIR fixture"
    )
    args = parser.parse_args()

    source = args.fixtures or args.fixture_source or DEFAULT_FIXTURE_SOURCE
    fixture = load_fixture(source)

    print(
        f"{fixture.get('manufacturer', 'Unknown')} {fixture.get('supportedModels', [''])[0]}"
    )
    for mode, temperature, fan in DEFAULT_CASES:
        compare_case(fixture["commands"], mode, temperature, fan)


if __name__ == "__main__":
    main()
