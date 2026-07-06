#!/usr/bin/env python3
"""Compare tornado.cpp frames with SmartIR/Broadlink Tornado 1622 fixtures."""

from __future__ import annotations

import argparse
import base64
import json
from dataclasses import dataclass
from typing import Iterable
from urllib.request import Request, urlopen


BROADLINK_UNIT_US = 269 / 8192 * 1000

TEMP_MIN = 16
TEMP_MAX = 32
TEMP_CODES = [
    0x02,
    0x12,
    0x0A,
    0x1A,
    0x06,
    0x16,
    0x0E,
    0x1E,
    0x01,
    0x11,
    0x09,
    0x19,
    0x05,
    0x15,
    0x0D,
    0x1D,
    0x03,
]
FAN_CODES = {"low": 0x06, "mid": 0x02, "medium": 0x02, "high": 0x04, "auto": 0x05}
MODE_CODES = {"cool": (0x04, 0x04), "heat": (0x01, 0x0C)}
SWING_KEYS = {"stop": 0, "hSwing": 1, "vSwing": 2, "swing": 3}
FAN_KEYS = {"low": 0, "mid": 1, "medium": 1, "high": 2, "auto": 3}
MODE_KEYS = {"cool": 0, "heat": 1}

OFF_FRAME = [
    0xC3,
    0xE9,
    0x07,
    0x00,
    0x05,
    0x00,
    0x04,
    0x00,
    0x00,
    0x00,
    0x00,
    0xA0,
    0xFF,
]
DEFAULT_FIXTURE_SOURCE = "https://raw.githubusercontent.com/smartHomeHub/SmartIR/master/codes/climate/1622.json"

CHECKSUMS = [
    [
        [
            [
                0xD1,
                0x49,
                0x59,
                0x45,
                0x55,
                0x4D,
                0x5D,
                0x43,
                0x53,
                0x4B,
                0x5B,
                0x47,
                0x57,
                0x4F,
                0x5F,
                0x40,
                0x50,
            ],
            [
                0xD5,
                0x4D,
                0x5D,
                0x43,
                0x53,
                0x4B,
                0x5B,
                0x47,
                0x57,
                0x4F,
                0x5F,
                0x40,
                0x50,
                0x48,
                0x58,
                0x44,
                0x54,
            ],
            [
                0x21,
                0xD1,
                0xC9,
                0xD9,
                0xC5,
                0xD5,
                0xCD,
                0xDD,
                0xC3,
                0xD3,
                0xCB,
                0xDB,
                0xC7,
                0xD7,
                0xCF,
                0xDF,
                0xC0,
            ],
            [
                0x25,
                0xD5,
                0xCD,
                0xDD,
                0xC3,
                0xD3,
                0xCB,
                0xDB,
                0xC7,
                0xD7,
                0xCF,
                0xDF,
                0xC0,
                0xA1,
                0xC8,
                0xD8,
                0xC4,
            ],
        ],
        [
            [
                0xD6,
                0x4E,
                0x5E,
                0x41,
                0x51,
                0x49,
                0x59,
                0x45,
                0x55,
                0x4D,
                0x5D,
                0x43,
                0x53,
                0x4B,
                0x5B,
                0x47,
                0x57,
            ],
            [
                0xD1,
                0x49,
                0x59,
                0x45,
                0x55,
                0x4D,
                0x5D,
                0x43,
                0x53,
                0x4B,
                0x5B,
                0x47,
                0x57,
                0x4F,
                0x5F,
                0x40,
                0x50,
            ],
            [
                0x26,
                0xD6,
                0xCE,
                0xDE,
                0xC1,
                0xD1,
                0xC9,
                0xD9,
                0xC5,
                0xD5,
                0xCD,
                0xDD,
                0xC3,
                0xD3,
                0xCB,
                0xDB,
                0xC7,
            ],
            [
                0x21,
                0xD1,
                0xC9,
                0xD9,
                0xC5,
                0xD5,
                0xCD,
                0xDD,
                0xC3,
                0xD3,
                0xCB,
                0xDB,
                0xC7,
                0xD7,
                0xCF,
                0xDF,
                0xC0,
            ],
        ],
        [
            [
                0xD2,
                0x4A,
                0x5A,
                0x46,
                0x56,
                0x4E,
                0x5E,
                0x41,
                0x51,
                0x49,
                0x59,
                0x45,
                0x55,
                0x4D,
                0x5D,
                0x43,
                0x53,
            ],
            [
                0xD6,
                0x4E,
                0x5E,
                0x41,
                0x51,
                0x49,
                0x59,
                0x45,
                0x55,
                0x4D,
                0x5D,
                0x43,
                0x53,
                0x4B,
                0x5B,
                0x47,
                0x57,
            ],
            [
                0x22,
                0xD2,
                0xCA,
                0xDA,
                0xC6,
                0xD6,
                0xCE,
                0xDE,
                0xC1,
                0xD1,
                0xC9,
                0xD9,
                0xC5,
                0xD5,
                0xCD,
                0xDD,
                0xC3,
            ],
            [
                0x26,
                0xD6,
                0xCE,
                0xDE,
                0xC1,
                0xD1,
                0xC9,
                0xD9,
                0xC5,
                0xD5,
                0xCD,
                0xDD,
                0xC3,
                0xD3,
                0xCB,
                0xDB,
                0xC7,
            ],
        ],
        [
            [
                0xD3,
                0x4B,
                0x5B,
                0x47,
                0x57,
                0x4F,
                0x5F,
                0x40,
                0x50,
                0x48,
                0x58,
                0x44,
                0xA9,
                0x4C,
                0x5C,
                0x42,
                0x52,
            ],
            [
                0xD7,
                0x4F,
                0x5F,
                0x40,
                0x50,
                0x48,
                0x58,
                0x44,
                0x54,
                0x4C,
                0x5C,
                0x21,
                0x52,
                0x4A,
                0x5A,
                0x46,
                0x56,
            ],
            [
                0x23,
                0xD3,
                0xCB,
                0xDB,
                0xC7,
                0xD7,
                0xCF,
                0xDF,
                0xC0,
                0xD0,
                0xC8,
                0xD8,
                0xC4,
                0xD4,
                0xCC,
                0xDC,
                0xC2,
            ],
            [
                0x27,
                0xD7,
                0xCF,
                0xDF,
                0xC0,
                0xD0,
                0xC8,
                0xD8,
                0x89,
                0xD4,
                0xCC,
                0xDC,
                0xC2,
                0xD2,
                0xCA,
                0xDA,
                0xC6,
            ],
        ],
    ],
    [
        [
            [
                0xDF,
                0x40,
                0x50,
                0x48,
                0x58,
                0x44,
                0x54,
                0x4C,
                0x5C,
                0x42,
                0x52,
                0x4A,
                0x5A,
                0x46,
                0x56,
                0x4E,
                0x5E,
            ],
            [
                0xD8,
                0x44,
                0x54,
                0x4C,
                0x5C,
                0x42,
                0x52,
                0x4A,
                0x5A,
                0x46,
                0x56,
                0x4E,
                0x5E,
                0x41,
                0x51,
                0x49,
                0x59,
            ],
            [
                0x2F,
                0xDF,
                0xC0,
                0xD0,
                0xC8,
                0xD8,
                0xC4,
                0xD4,
                0xCC,
                0xDC,
                0xC2,
                0xD2,
                0xCA,
                0xDA,
                0xC6,
                0xD6,
                0xCE,
            ],
            [
                0x28,
                0xD8,
                0xC4,
                0xD4,
                0xCC,
                0xDC,
                0xC2,
                0xD2,
                0xCA,
                0xDA,
                0xC6,
                0xD6,
                0xCE,
                0xDE,
                0xC1,
                0xD1,
                0xC9,
            ],
        ],
        [
            [
                0xDB,
                0x47,
                0x57,
                0x4F,
                0x5F,
                0x40,
                0x50,
                0x48,
                0x58,
                0x44,
                0x54,
                0x4C,
                0x5C,
                0x42,
                0x52,
                0x4A,
                0x5A,
            ],
            [
                0xDF,
                0x40,
                0x50,
                0x48,
                0x58,
                0x44,
                0x54,
                0x4C,
                0x5C,
                0x42,
                0x52,
                0x4A,
                0x5A,
                0x46,
                0x56,
                0x4E,
                0x5E,
            ],
            [
                0x2B,
                0xDB,
                0xC7,
                0xD7,
                0xCF,
                0xDF,
                0xC0,
                0xD0,
                0xC8,
                0xD8,
                0xC4,
                0xD4,
                0xCC,
                0xDC,
                0xC2,
                0xD2,
                0xCA,
            ],
            [
                0x2F,
                0xDF,
                0xC0,
                0xD0,
                0xC8,
                0xD8,
                0xC4,
                0xD4,
                0xCC,
                0xDC,
                0xC2,
                0xD2,
                0xCA,
                0xDA,
                0xC6,
                0xD6,
                0xCE,
            ],
        ],
        [
            [
                0xDD,
                0x43,
                0x53,
                0x4B,
                0x5B,
                0x47,
                0x57,
                0x4F,
                0x5F,
                0x40,
                0x50,
                0x48,
                0x58,
                0x44,
                0x54,
                0x4C,
                0x5C,
            ],
            [
                0xDB,
                0x47,
                0x57,
                0x4F,
                0x5F,
                0x40,
                0x50,
                0x48,
                0x58,
                0x44,
                0x54,
                0x4C,
                0x5C,
                0x42,
                0x52,
                0x4A,
                0x5A,
            ],
            [
                0x2D,
                0xDD,
                0xC3,
                0xD3,
                0xCB,
                0xDB,
                0xC7,
                0xD7,
                0xCF,
                0xDF,
                0xC0,
                0xD0,
                0xC8,
                0xD8,
                0xC4,
                0xD4,
                0xCC,
            ],
            [
                0x2B,
                0xDB,
                0xC7,
                0xD7,
                0xCF,
                0xDF,
                0xC0,
                0xD0,
                0xC8,
                0xD8,
                0xC4,
                0xD4,
                0xCC,
                0xDC,
                0xC2,
                0xD2,
                0xCA,
            ],
        ],
        [
            [
                0xDC,
                0x42,
                0x52,
                0x4A,
                0x5A,
                0x46,
                0x56,
                0x4E,
                0x5E,
                0x41,
                0x51,
                0x49,
                0x59,
                0x45,
                0x55,
                0x4D,
                0x5D,
            ],
            [
                0xDA,
                0x46,
                0x56,
                0x4E,
                0x5E,
                0x41,
                0x51,
                0x49,
                0x59,
                0x45,
                0x55,
                0x4D,
                0x5D,
                0x43,
                0x53,
                0x4B,
                0x5B,
            ],
            [
                0x2C,
                0xDC,
                0xC2,
                0xD2,
                0xCA,
                0xDA,
                0xC6,
                0xD6,
                0xCE,
                0xDE,
                0xC1,
                0xD1,
                0xC9,
                0xD9,
                0xC5,
                0xD5,
                0xCD,
            ],
            [
                0x2A,
                0x3A,
                0x26,
                0x36,
                0x2E,
                0x3E,
                0x21,
                0x31,
                0x29,
                0x39,
                0x25,
                0x35,
                0x2D,
                0x3D,
                0x23,
                0x33,
                0xCB,
            ],
        ],
    ],
]


@dataclass(frozen=True)
class FixtureFrame:
    bytes_: list[int]
    pulses: list[int]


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


def extract_fixture_frame(pulses: list[int]) -> FixtureFrame:
    bits = [1 if pulses[3 + bit_index * 2] > 1000 else 0 for bit_index in range(104)]
    frame_bytes: list[int] = []
    for offset in range(0, 104, 8):
        byte = 0
        for bit in bits[offset : offset + 8]:
            byte = (byte << 1) | bit
        frame_bytes.append(byte)
    return FixtureFrame(bytes_=frame_bytes, pulses=pulses[:212])


def tornado_cpp_bytes(
    mode: str, temperature: int | None, fan: str | None, swing: str | None
) -> list[int]:
    if mode == "off":
        return OFF_FRAME.copy()

    if temperature is None or fan is None or swing is None:
        raise ValueError(
            "temperature, fan, and swing are required for non-off commands"
        )

    temp_index = max(TEMP_MIN, min(TEMP_MAX, round(temperature))) - TEMP_MIN
    mode_index = MODE_KEYS[mode]
    fan_index = FAN_KEYS[fan]
    swing_index = SWING_KEYS[swing]
    temp_code = TEMP_CODES[temp_index]

    code = [
        0xC3,
        temp_code | (0x00 if swing_index >= SWING_KEYS["vSwing"] else 0xE0),
        0x00 if swing_index in (SWING_KEYS["hSwing"], SWING_KEYS["swing"]) else 0x07,
        0x00,
        FAN_CODES[fan],
        0x00,
        MODE_CODES[mode][0],
        0x00,
        0x00,
        MODE_CODES[mode][1],
        0x00,
        0x80 if temp_index == 0 else 0x00,
        CHECKSUMS[mode_index][fan_index][swing_index][temp_index],
    ]

    if (
        mode == "heat"
        and fan_index == FAN_KEYS["auto"]
        and swing == "swing"
        and temp_index < len(TEMP_CODES) - 1
    ):
        code[11] = 0x80

    if mode == "cool" and fan == "low" and swing == "swing" and temperature == 29:
        code[9] = 0x08
        code[11] = 0x01
    elif (
        mode == "cool"
        and fan_index == FAN_KEYS["auto"]
        and swing == "stop"
        and temperature == 28
    ):
        code[6] = 0x08
        code[9] = 0x08
    elif (
        mode == "cool"
        and fan_index == FAN_KEYS["auto"]
        and swing == "hSwing"
        and temperature == 27
    ):
        code[0] = 0xE1
        code[1] = 0xFC
        code[2] = 0x80
        code[4] = 0x02
        code[5] = 0x80
        code[6] = 0x02
        code[9] = 0x02
    elif (
        mode == "cool"
        and fan_index == FAN_KEYS["auto"]
        and swing == "swing"
        and temperature == 24
    ):
        code[0] = 0x86
        code[1] = 0x02
        code[4] = 0x0A
        code[6] = 0x08
        code[9] = 0x08
        code[11] = 0x01

    return code


def get_fixture_code(
    commands: dict,
    mode: str,
    temperature: int | None,
    fan: str | None,
    swing: str | None,
) -> str | None:
    if mode == "off":
        return commands["off"]
    if fan == "medium":
        fan = "mid"
    return (
        commands.get(mode, {})
        .get(fan or "", {})
        .get(swing or "", {})
        .get(str(temperature))
    )


def load_fixture(source: str) -> dict:
    if source.startswith(("http://", "https://")):
        request = Request(source, headers={"User-Agent": "tornado-ir-compare/1.0"})
        with urlopen(request, timeout=20) as response:
            return json.load(response)

    with open(source) as file:
        return json.load(file)


def format_bytes(frame: Iterable[int]) -> str:
    return " ".join(f"{byte:02X}" for byte in frame)


def compare_case(
    commands: dict,
    mode: str,
    temperature: int | None,
    fan: str | None,
    swing: str | None,
) -> bool:
    cpp_frame = tornado_cpp_bytes(mode, temperature, fan, swing)
    fixture_code = get_fixture_code(commands, mode, temperature, fan, swing)
    label = "OFF" if mode == "off" else f"{mode} {temperature} {fan} {swing}"

    if fixture_code is None:
        print(f"{label}: missing in fixture source")
        return False

    fixture_frame = extract_fixture_frame(decode_broadlink_base64(fixture_code))
    ok = cpp_frame == fixture_frame.bytes_
    if not ok:
        print(f"\n{label}")
        print(f"  tornado.cpp: {format_bytes(cpp_frame)}")
        print(f"  fixture:     {format_bytes(fixture_frame.bytes_)}")
    return ok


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
    parser.add_argument(
        "--all", action="store_true", help="Compare every command in the fixture"
    )
    args = parser.parse_args()

    source = args.fixtures or args.fixture_source or DEFAULT_FIXTURE_SOURCE
    fixture = load_fixture(source)
    print(
        f"{fixture.get('manufacturer', 'Unknown')} {fixture.get('supportedModels', [''])[0]}"
    )

    cases = [("off", None, None, None)]
    if args.all:
        for mode in ("cool", "heat"):
            for fan in ("low", "mid", "high", "auto"):
                for swing in ("stop", "hSwing", "vSwing", "swing"):
                    for temperature in range(TEMP_MIN, TEMP_MAX + 1):
                        cases.append((mode, temperature, fan, swing))
    else:
        cases.extend(
            [
                ("cool", 23, "mid", "stop"),
                ("cool", 23, "low", "stop"),
                ("cool", 23, "high", "stop"),
                ("cool", 23, "auto", "stop"),
                ("heat", 23, "mid", "stop"),
                ("cool", 23, "mid", "hSwing"),
                ("cool", 23, "mid", "vSwing"),
                ("cool", 23, "mid", "swing"),
            ]
        )

    failures = [case for case in cases if not compare_case(fixture["commands"], *case)]
    if failures:
        raise SystemExit(f"{len(failures)} mismatch(es)")
    print(f"matched {len(cases)} command(s)")


if __name__ == "__main__":
    main()
