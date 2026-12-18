[← Back to the project README](../README.md)

# One protocol core for ESPHome and Matter

The `levoit` component speaks to the purifier's MCU over UART and maps what it
hears to ESPHome entities. A Matter firmware ([#147](https://github.com/tuct/levoit/issues/147))
needs the first part unchanged and maps it to Matter clusters instead. This
page is the plan to share that first part. Each step leaves ESPHome users
exactly where they were.

## What is shared and what is not

| | Shared | Per variant |
|---|---|---|
| Protocol | frames, checksum, ACKs; the status decoders and command builders of every model; the timers; CADR and filter tracking | |
| Mapping | | ESPHome: entities. Matter: fan, air quality, PM2.5 and filter clusters |
| Platform | | UART driver, saved values, timers, logging, OTA, pairing |

From step 3, the protocol is a core of its own: `LevoitDevice`
(`levoit_device.h/.cpp`) with the decoders and builders (`*_status.cpp`,
`*_commands.cpp`, `decoder.cpp`, `tlv.cpp`). The core is approximately 4,500
lines. It builds with a plain `g++` and depends only on the standard library.
The ESPHome component `Levoit` (`levoit.h/.cpp`, 500 lines) owns one core and
feeds it the UART. It also implements the two interfaces that the core talks
through. From step 4, the folder is also an ESP-IDF component. Thus, a Matter
firmware pulls it in with the component manager at a tag of this repo.

## Steps

### 1. Shims, and a host build that proves them (done, #155)

* `levoit_log.h` picks the log macros: ESPHome's, ESP-IDF's, or `stderr` on a
  host. The protocol files include it instead of `esphome/core/log.h`. They
  drop `esphome/core/defines.h`, which none of them used.
* `fan_modes.h` takes a plain string instead of ESPHome's `StringRef`.
* `tests/host/levoit_frame_test.cpp` builds the frame layer (`levoit_message.h`,
  `tlv.cpp`, `decoder_helpers.h`, `fan_modes.h`, `types.h`) with a plain `g++`.
  It checks the frame layer against frames captured from a Vital 100S. The
  *Host tests* workflow runs it on every PR.

Nothing changes for an ESPHome build: the same macros expand, from the same
header.

### 2. The core owns the state; the host hears about changes (done, #157)

The decoders already speak in typed enums, not entities. They contain
approximately a hundred
`publish_*(SwitchType::…, NumberType::…, SensorType::…, …)` calls. They also
contain approximately thirty `try_get_*_state` read-backs over the same enums
(`types.h`). Thus, `levoit_state.h` holds one typed `LevoitState` and a
`LevoitHost` interface. `LevoitState` has a known-flag and a value for each
enum slot, plus the fan's power/speed/mode. `LevoitHost` has one method for
each kind of slot. `Levoit` owns the state and implements the host:

* `publish_*` records the slot and calls the host method only when the value
  changed. The host methods are the old `publish_*` bodies. They include
  entity dedup, room size rounding and select option checks. Thus, what
  reaches Home Assistant is unchanged. A Matter firmware implements the same
  seven methods and maps to clusters.
* `try_get_*` reads the state. A slot is known after the MCU reports it or a
  command requests it. It does not matter if the entity is in the YAML. The
  `on_*_command` entry points write the requested value first, as the
  optimistic entity publish did. `LevoitNumber` reports its restored values at
  boot. For a builder, this is the one visible change. A field with no
  configured entity now echoes what the MCU reported, not a default.
* The decoders do not change. They still take `Levoit *`, which step 3 turns
  into the core.
* `tests/host/levoit_state_test.cpp` builds the state with a plain `g++`.

The design uses one struct keyed by the existing enums, not one for each
model. A model fills the slots that it has. (The shape is agreed with
tadhglewis in [#147](https://github.com/tuct/levoit/issues/147). The first
idea was to forward entity-shaped `publish_*` calls to the host. That idea
would have made Matter rebuild the state from them.) The Sprout's LED ring
light (`publish_sprout_light`) stays a separate call for now. It joins the
state when the Sprout receives its Matter mapping.

### 3. Split `levoit.cpp` (done, #158)

* **`LevoitDevice`** (`levoit_device.h/.cpp`) contains:
  * UART framing and the parser, `process_message`, the ACKs and `sendCommand`
  * the `on_*_command` mapping
  * the timers (the MCU's and the Superior's ESP-side one)
  * CADR and filter tracking
  * the Wi-Fi and filter LEDs
  * the Eleva auto config and local time
  * the bulk-prefs cache
  * from step 2, the state and `publish_*` / `try_get_*`.

  The decoders and builders take a `LevoitDevice *`. The decoder's payload
  dedup cache lives in the device. Before this step, it was a process-wide
  static.
* **`LevoitPlatform`** (`levoit_platform.h`) is the interface for:
  * write bytes
  * milliseconds since boot
  * named one-shot timeouts
  * load and save a `uint32` by key (used CADR, runtime). The ESPHome side
    hashes the key the way the component always did, so saved counters
    survive.
  * the local time when there is a clock
  * the network state for the Wi-Fi LED.

  Inbound, it has `on_time_synced()` for the Eleva.
* **`Levoit`** (`levoit.h/.cpp`) is a `Component` and `UARTDevice`. It:
  * implements `LevoitHost` and `LevoitPlatform`
  * owns one `LevoitDevice`
  * reads the UART in `loop` and hands the bytes to `receive()`
  * calls `tick()`
  * forwards what the platform entities call.

  The nine platform directories are unchanged.
* **`tests/host/levoit_device_test.cpp`** drives the real core and decoders
  through a fake platform and host. It checks that:
  * captured Core 300S frames decode to the state that the host hears
  * the ACKs match the capture byte for byte
  * a command goes out well formed
  * counters restore through the platform
  * CADR tracking runs on the state
  * the Wi-Fi LED follows the network
  * the parser survives fragments, bad lengths, bad checksums, silence,
    bursts and a millisecond wrap.

  It replaces `test_uart_integrity.py`, which compiled the parser by slicing
  `levoit.cpp` as text.

These small changes apply to an ESPHome build:

* CADR and filter tracking read the fan from the device state, not from the
  fan entity. Thus, they also run in a config without a fan entity.
* Filter life goes through `publish_sensor`. Thus, the component no longer
  re-sends an unchanged value every 10 s.
* The core formats the hex in TX logs.

**3b (done, #163 into #158):** the core moves to namespace `levoit`. No core
file mentions `esphome` any more. The ESPHome side moves to
`esphome::levoit_component`, not `esphome::levoit` as first planned. The
reason is that ESPHome's generated `main.cpp` says `using namespace esphome;`.
Thus, a bare `levoit::` there would be ambiguous between the two. Codegen
names the new namespace for the component classes and `::levoit` for the
enums (`levoit_core_ns` in `__init__.py`). `esphome_ns.h` makes the core's
names visible on the ESPHome side. The move is mechanical. Only the namespace
lines changed, and the code inside keeps its indentation.

### 4. Packaging for a Matter firmware (this branch)

`components/levoit` is an ESP-IDF component as well. `CMakeLists.txt` lists
the core sources (not the ESPHome glue). `idf_component.yml` is the component
manager manifest. The *Version check* workflow keeps its version equal to
`VERSION`. A project depends on it with this entry:

```yaml
dependencies:
  levoit:
    git: https://github.com/tuct/levoit.git
    path: components/levoit
    version: "<tag>"
```

The project also implements the two interfaces and keeps its own mapping
layer. [levoit-matter](https://github.com/tadhglewis/levoit-matter) does this
from its PR 6. It runs on `LevoitDevice`, and it deleted its own decoder,
builders and frame code. It checks parity against every frame in the Core 300S
capture. In return, it receives the protocol of every model here, not only the
Core 200S to 600S. It also receives later fixes for free.

`tests/idf` is the smallest such project. The *IDF component* workflow builds
it with ESP-IDF's own flags on every change to the component. Thus, the core
cannot quietly stop building outside ESPHome.

The work on this step settled two facts:

* ESPHome copies only `.c .cpp .h .hpp .ino .tcc` into its build. Thus,
  ESPHome does not see the two packaging files, and the core stays at the top
  level of the folder.
* The core builds warning-free with logs enabled. Thus, a consumer needs no
  `-Wno-*` flags.

## Decisions and what is still open

* **Namespace:** from 3b, the core is in a neutral `levoit`. The ESPHome side
  is `esphome::levoit_component` (refer to 3b for why not `esphome::levoit`).
  levoit-matter renames its own `levoit` namespace so that the two do not
  collide (agreed in #147).
* **Philips:** a separate protocol in `components/philips`, same shape, later.
* **LV600S:** `components/lv600s_humidifier` (#152) speaks the same Levoit
  frame with a fixed-layout payload at 9600 baud. The goal is `model: LV600S`
  in `levoit` after the core exists.
