# Compile tests

Self-contained ESPHome configs that build the `philips` component without a
`secrets.yaml`. The Wi-Fi and API credentials are inline dummies. The configs
use `../..` as the external component source, so they always build the working
copy.

[`.github/workflows/compile-tests.yml`](../../../.github/workflows/compile-tests.yml)
runs them on every pull request that touches `components/`. To run them locally:

```bash
cd components/philips/tests
esphome compile test-all-entities.yaml
```

## What each one is for

| Config | Catches |
|--------|---------|
| `test-all-entities.yaml` | Codegen for **every entity type on every platform** (`AC0951`, the model with the most entities). If you add an entry to a `TYPE_MAP` without working codegen, this config fails. |
| `test-fan-only.yaml` | Sources that include a platform header **without guarding on `USE_PHILIPS_*`**. With only a fan configured, ESPHome copies no `switch/`, `select/`, `number/` … directories. Thus an unguarded include cannot resolve. |
| `test-foreign-platforms.yaml` | The subtler variant. `template` entities supply the platforms, so the **generic** `USE_SWITCH` / `USE_SELECT` / … macros are defined. But ESPHome copies no philips platform directory. A guard on those generic macros instead of `USE_PHILIPS_*` breaks exactly here. |

The last config is the regression test for a real bug. Before the
`USE_PHILIPS_*` guards, an `AC0650` config with an unrelated `template` switch
did not compile. The error was `fatal error: switch/philips_switch.h: No such file`.

## Why not one config per model

`model:` is a runtime enum. The C++ branch of every model compiles, whichever
model a config selects. Thus, configs for each model would add build time, but
no compile coverage. At compile time, only *which platforms are present*
changes. These three configs cover that.

These tests do not cover the runtime behaviour of each model. That still needs
hardware. In particular, no one has tested the `AC0950` on a device.

## Adding a type

1. Add the type to the `TYPE_MAP` of the platform.
2. Add the same entry to `test-all-entities.yaml`.
