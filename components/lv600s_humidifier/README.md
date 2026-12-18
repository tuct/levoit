# LV600S humidifier (development)

This is a separate fixed-layout component for the LV600S, at 9600 baud. It does
not change the `levoit` purifier/TLV component or the Superior 6000S model.

Refer to the [device guide](../../devices/levoit-lv600s) and the
[protocol notes](../../devices/levoit-lv600s/PROTOCOL.md). The parent block supports
optional sensors, binary sensors and text sensors. The controls use ordinary ESPHome
template entities from the example. The component does not create a fake fan or filter.
Its `model: LV600S` and `esp_version` use the shared repository version source.

Validation covers a full ESP32 single-core build and C++ protocol, queue and
state tests. One EU LV600S with MCU 1.0.56 ran this component. The
[device README](../../devices/levoit-lv600s/README.md#verification) lists the
checks on that unit. CI builds the component at ESPHome 2026.6.0 (minimum) and latest.

This component is a stepping stone. The LV600S speaks the same Levoit frame as
the purifiers (`A5`, control, sequence, length, inverted-sum checksum,
`01 cmd_lo cmd_hi 00` body). Only its payload is different: it has a fixed layout
instead of TLV, at 9600 baud. The goal is `model: LV600S` inside the `levoit`
component when the shared protocol core from [#147](https://github.com/tuct/levoit/issues/147)
exists. Do not build on `lv600s_humidifier` as a stable name.

```sh
python components/lv600s_humidifier/tests/test_protocol.py
esphome compile components/lv600s_humidifier/tests/test-all-entities.yaml
```

The default native test enables ASan+UBSan. Set `LEVOIT_TEST_SANITIZERS=undefined`
only on hosts where the ASan runtime itself does not work. Do not describe that as
an ASan success. The test never contacts a device.

## Unreleased

- Add the fixed-layout MCU protocol, confirmed setters, timer tracking and safety diagnostics for LV600S.
