# ESPHome IR Components

External ESPHome components for air conditioners.

The current implementation provides `climate` platforms for Tadiran and Tornado
air conditioners:

```yaml
climate:
  - platform: tadiran
    name: "Tadiran AC"
    transmitter_id: ir_transmitter
    model: tac490

  - platform: tornado
    name: "Tornado AC"
    transmitter_id: ir_transmitter
    model: master22
```

The Tadiran implementation is based on the main protocol from
[arikfe/IRTadiran](https://github.com/arikfe/IRTadiran), adapted to ESPHome's
`climate_ir::ClimateIR` component model.

The Tornado Master-22 X implementation is based on SmartIR climate fixture
[`1622.json`](https://raw.githubusercontent.com/smartHomeHub/SmartIR/master/codes/climate/1622.json).

## Status

Implemented:

- `platform: tadiran`
- `platform: tornado`
- IR transmit support through ESPHome `remote_transmitter`
- Tadiran: cool, heat, dry, fan-only, off
- Tadiran: fan auto, low, medium, high
- Tadiran: vertical swing on/off
- Tadiran: temperature range 16C to 30C
- Tadiran: platform-level `model` option (currently only `tac490`, default `tac490`)
- Tadiran: original remote receive support through ESPHome `remote_receiver`
- Tornado Master-22 X: cool, heat, off
- Tornado Master-22 X: fan auto, low, medium, high
- Tornado Master-22 X: swing off, horizontal, vertical, both
- Tornado Master-22 X: temperature range 16C to 32C
- Tornado Master-22 X: platform-level `model` option (currently only `master22`, default `master22`)
- Tornado Master-22 X: remote receive support through ESPHome `remote_receiver`
- `receiver_id` support

Not implemented yet:

- Hardware-verified frame fixtures for specific Tadiran models
- Tornado dry, fan-only, and heat_cool modes; these are not present in the
  SmartIR 1622 fixture

## Usage

Use this repository directly from Git:

```yaml
external_components:
  - source:
      type: git
      url: https://github.com/liranbg/esphome-components
      ref: main
    components:
      - tadiran
      - tornado
```

`ref` is optional, but recommended so you can pin to a known branch/tag/commit.

If you prefer working from a local checkout, you can also use:

```yaml
external_components:
  - source:
      type: local
      path: components
    components:
      - tadiran
      - tornado
```

Configure a transmitter and the climate entities:

```yaml
remote_transmitter:
  - pin:
      number: GPIOXX
    carrier_duty_percent: 50%
    id: ir_transmitter

remote_receiver:
  - pin:
      number: GPIOYY
    id: ir_receiver

climate:
  - platform: tadiran
    name: "Tadiran AC"
    transmitter_id: ir_transmitter
    receiver_id: ir_receiver
    model: tac490

  - platform: tornado
    name: "Tornado AC"
    transmitter_id: ir_transmitter
    receiver_id: ir_receiver
    model: master22
```

For a complete local compile example, see `test_components.yaml`.

## Protocol Notes

The current `tadiran` implementation follows the main `IRTadiran` protocol:

- 8-byte state frame
- 38 kHz carrier
- Header mark/space around `8000/4000`
- Two repeated frames
- LSB-first byte encoding
- `1` bit timing: `1618/545`
- `0` bit timing: `545/1618`
- Temperature encoded as `2 * temperature`
- Mode and fan packed into byte `1`
- Original remote capture for cool 22C auto fan decodes to `01 41 2C 00 00 30 00 17`
- Swing flag in byte `6`
- Checksum in byte `7`


The current `tornado` implementation follows SmartIR `1622.json`:

- 13-byte state frame
- 38 kHz carrier
- Header mark/space around `9650/4900`
- Single 104-bit frame
- MSB-first byte encoding
- `1` bit timing: `560/1800`
- `0` bit timing: `560/600`
- Temperature encoded with the SmartIR fixture lookup table for 16C to 32C
- Cool/heat, fan, and swing state bytes derived from the SmartIR fixture
- Final checksum byte is fixture-derived for each supported state

## Development

Validate the example config:

```sh
.venv/bin/esphome config test_components.yaml
```

Compile it:

```sh
.venv/bin/esphome compile test_components.yaml
```

Run YAML lint:

```sh
make lint
```

Format the C++ files:

```sh
make fmt
```

## Attribution

Protocol logic is adapted from
[arikfe/IRTadiran](https://github.com/arikfe/IRTadiran), which is MIT licensed.
