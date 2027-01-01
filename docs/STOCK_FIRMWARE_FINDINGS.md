# Levoit Vital 200S Pro — Stock Firmware UART Analysis

## 1. Overview

This document is a read-only analysis of the stock Levoit ESP firmware
on the Vital 200S Pro. The analysis identifies the UART command path
that the device uses for sleep, quick-clean, white-noise and daytime
preference writes. The analysis does not execute code and does not send
UART writes. This document records the firmware image, the dispatcher
table and the SET handler. With this data, a future contributor who
extends the ESPHome component for a related Levoit model can re-derive
analogous findings. That contributor does not have to repeat the
analysis.

**Firmware analyzed:** `VS_WFON_APR_LAP-V201S-AEUR_OFL_EU` v1.3.0-rc1,
compiled 2025-03-25, ESP-IDF dc489539. The backup file is 4,194,304
bytes. It starts with `0xE9` (ESP image magic).

**Headline findings:**

* The bulk-preferences SET is a single 12-TLV write at CMD `02 02 55`,
  local tags `0x04..0x0F`. The function at `0x420075a6` emits it.
* Tag `0x04` (sleep_type) gates writes to tags `0x05..0x0F`. When
  `0x04 = 0x00`, the MCU silently drops the other 11 fields.
* The storage model is a single shared field set for all "preset"
  labels. It does not use per-preset slots.
* The local-tag ↔ status-TLV mapping is monotonic:
  `set_tag = status_tlv − 0x14`.

---

## 2. UART frame structure

### 2.1 Frame envelope

Every ESP↔MCU frame uses the layout that
[`LEVOIT_UART.md`](../LEVOIT_UART.md) already documents:

```
A5 22 <ctr> <len> 00 <chk> <cmd[0]> <cmd[1]> <cmd[2]> 00 <payload...>
```

`A5` is the start byte. `0x22` is the SEND message type for commands.
`<ctr>` is the per-direction sequence counter. It increments with each
frame. `<len>` is the total frame length. `<chk>` is the one-byte
checksum. It covers the whole frame except byte index 5 (the checksum
field itself).

### 2.2 The `klv_pack` helper (`0x4200b568`)

Every Vital command builder composes its payload with a shared
serialization helper. This is the reverse-engineered signature:

```c
size_t klv_pack(void   *buf,
                size_t  buf_size,
                uint8_t tag,
                int16_t len,
                const void *value_ptr);
//              a0      a1          a2          a3          a4
```

The disassembly at `0x4200b568..0x4200b630` gives this behavior:

| `len`        | Bytes written                                                  | Return value |
|--------------|----------------------------------------------------------------|--------------|
| 0            | `{tag, 0x00}` — 2 bytes, `value_ptr` ignored                   | 2            |
| 1..127       | `{tag, len, *memcpy(value_ptr, len)}` — `len + 2` bytes        | `len + 2`    |
| 128..32767   | `{tag, (len>>8) \| 0x80, len & 0xFF, value...}` long-form      | `len + 3`    |

If `buf == NULL`, the function does not copy. It returns the size that
it would write. To chain calls, a caller advances `buf` by the previous
return value.

---

## 3. The UART send dispatcher (`0x42006e46`)

### 3.1 Calling convention

Every sender call site has the same shape:

```
<prepare TLV payload in sp+N>
c.lui   a0, 0x5
addi    a0, a0, <imm>        # a0 = 0x5XXX  ← key constant
jal     ra, 0x42006e46       # send_uart_dispatcher
c.beqz  a0, <skip_error>     # return value 0 = success
<log error>
```

The dispatcher accepts a 16-bit "key" in register `a0`. The key encodes
`(cmd[2] << 8) | cmd[1]`. `cmd[0] = 0x02` is implicit (the Vital
command-family prefix).

### 3.2 Internal behavior

The dispatcher is **not a UART writer**. It assembles a 135-byte
heap-allocated message envelope and a 24-byte routing struct on the
stack. Then it posts to a queue. A downstream UART task consumes this
queue:

```
0x42006e46(key=a0, a1, buf=a2, len=a3, a4):
  alloc 135-byte envelope (heap), zero-initialise
  write 24-byte routing struct on stack:
    struct[4]  = 1
    struct[8]  = key                       (e.g. 0x5505)
    struct[12] = buf  (TLV payload ptr)
    struct[16] = len  LE16
    struct[20] = envelope_ptr              (set later)
  envelope[0]    = a1 byte (caller-supplied context byte)
  if a4 != 0:
    envelope[1]  = 0x01
    memcpy(envelope[2..61], a4, 60)        ; 60 bytes of context
  memcpy(envelope[62..62+len-1], buf, len) ; TLV payload
  envelope[102]  = len byte (truncated to 1B)
  jal 0x420113ca(0, &struct)               ; post to message queue
```

`0x42021024` is a heap-alloc trampoline that tail-calls into
`0x40390e92` (IRAM). `0x420113ca` is a generic queue poster. It hands
the routing struct to the downstream UART task. That downstream task
constructs the final wire frame. The dispatcher does not.

### 3.3 Identified key → CMD mappings

The analysis verified the dispatcher key encoding against every key
constant from an identified call site in the IROM segment:

| Key      | CMD bytes  | Feature                                                                  | Call-site PCs                                  |
|----------|------------|--------------------------------------------------------------------------|------------------------------------------------|
| `0x5502` | `02 02 55` | fan mode + auto-mode prefs                                               | `0x420070b2`, `0x42007574`, `0x42007722`       |
| `0x5503` | `02 03 55` | fan speed                                                                | `0x42007120`                                   |
| `0x5504` | `02 04 55` | display                                                                  | `0x42007198`                                   |
| `0x5511` | `02 11 55` | light detect                                                             | `0x42007796`                                   |
| `0x5140` | `02 40 51` | child lock                                                               | `0x42007322`                                   |
| `0x5141` | `02 41 51` | MCU reboot, tag `0x01` = 1 (not a child-lock variant) ¹                  | `0x420073f2`                                   |
| `0x5104` | `02 04 51` | production test state, tag `0x01` ¹                                      | `0x4200745a`                                   |
| `0x5105` | `02 05 51` | production test result, tag `0x01` status, tag `0x02` error code ¹       | `0x420074e4`                                   |
| `0x5107` | `02 07 51` | UART self-test, empty payload ¹                                          | `0x420077d0`                                   |
| `0x5144` | `02 44 51` | factory Wi-Fi self-test, MCU → ESP (1 = start, 2 = self-test OK) ¹       | (not yet pinpointed)                           |
| `0x5501` | `02 01 55` | status query, empty payload; the `0x12` ACK carries the full status ² | `0x42007818`                                   |
| `0x550a` | `02 0A 55` | factory FCT Wi-Fi status: region and ESP firmware version (not Sprout white noise) ¹ | `0x4200793a`                       |
| `0x5505` | `02 05 55` | filter: tag `0x01` = Check Filter LED, tag `0x03` = filter reset; refer to §6 ² | `0x420072ac`, `0x42007388`              |

¹ The feature name comes from the decompile in
[#272](https://github.com/tuct/levoit/issues/272). No capture in this
repository shows the frame. Treat it as unverified.

² The feature name comes from the decompile in #272. Captures on other
models with the same UART layer show the frame. The captures do not
come from a Vital 100S or 200S:

* `02 01 55`: Vital Pet Pro
  ([`session1.tsv`](../devices/levoit-vital-pet-pro/uart/session1.tsv)
  at 8.130 s, the `0x12` ACK has 94 bytes of status) and Sprout
  ([`uart_dumps`](../devices/levoit-sprout/uart/uart_dumps)).
* `02 05 55`: Vital Pet Pro. The MCU sends tag `0x03` when the panel
  filter reset is pressed
  ([`session20.tsv`](../devices/levoit-vital-pet-pro/uart/session20.tsv)
  at 9.339 s). The ESP sends tag `0x02` with the filter percent
  ([`session1.tsv`](../devices/levoit-vital-pet-pro/uart/session1.tsv)
  at 8.080 s).

The decompile in #272 also names two MCU → ESP keys that the send
dispatcher does not use. The ESP only receives them:

| Key      | CMD bytes  | Feature                                                                  |
|----------|------------|--------------------------------------------------------------------------|
| `0x5142` | `02 42 51` | power button hold: tag `0x01` = 2 (hold), 3 (start Wi-Fi pairing)        |
| `0x5143` | `02 43 51` | 15 s power button hold: factory reset ¹                                  |

The Vital Pet Pro captures show `02 42 51`
([`session24.tsv`](../devices/levoit-vital-pet-pro/uart/session24.tsv),
[`session25.tsv`](../devices/levoit-vital-pet-pro/uart/session25.tsv)).

The bulk-preferences SET (§4) also uses the "fan mode + auto-mode
prefs" key `0x5502`. The local-tag namespace under that CMD is wide
enough for multiple subsystems to coexist (§4.6).

---

## 4. Bulk-preferences SET — the 12-TLV write

For component implementation, refer to
[`MCU_2.0.0_baseline.md` §4.2](./MCU_2.0.0_baseline.md#42-set-tag--status-tlv-mapping).
It gives the SET-tag → status-TLV mapping in the format that a
decoder/builder needs.

### 4.1 Overview

| Item                    | Value                                              |
|-------------------------|----------------------------------------------------|
| Function entry          | `0x420075a6`                                       |
| Dispatcher call site    | `0x42007726`                                       |
| Dispatcher key          | `0x5502`                                           |
| CMD bytes               | `02 02 55`                                         |
| Caller-supplied context | 33-byte struct (passed as first arg)               |
| Payload size            | 39 bytes                                           |
| Total wire frame        | 49 bytes (39 payload + 10-byte envelope)           |

### 4.2 The 12 `klv_pack` calls

The function packs twelve TLVs in this exact order. It reads the source
bytes from offsets in the 33-byte input struct:

| # | Local tag | Length | Source (cfg offset) | Wire bytes                  |
|---|-----------|--------|---------------------|------------------------------|
| 1 | `0x04`    | 1      | `cfg[0]`            | `04 01 <b0>`                 |
| 2 | `0x05`    | 1      | `cfg[4]`            | `05 01 <b4>`                 |
| 3 | `0x06`    | 2 LE16 | `cfg[8..9]`         | `06 02 <b8> <b9>`            |
| 4 | `0x07`    | 1      | `cfg[10]`           | `07 01 <b10>`                |
| 5 | `0x08`    | 1      | `cfg[12]`           | `08 01 <b12>`                |
| 6 | `0x09`    | 2 LE16 | `cfg[16..17]`       | `09 02 <b16> <b17>`          |
| 7 | `0x0A`    | 1      | `cfg[18]`           | `0A 01 <b18>`                |
| 8 | `0x0B`    | 1      | `cfg[19]`           | `0B 01 <b19>`                |
| 9 | `0x0C`    | 2 LE16 | `cfg[20..21]`       | `0C 02 <b20> <b21>`          |
|10 | `0x0D`    | 1      | `cfg[24]`           | `0D 01 <b24>`                |
|11 | `0x0E`    | 1      | `cfg[28]`           | `0E 01 <b28>`                |
|12 | `0x0F`    | 1      | `cfg[32]`           | `0F 01 <b32>`                |

After the twelfth `klv_pack` returns, the function loads
`addi a0, a0, 1282 # 0x5502` and `jal 0x42006e46` to dispatch.

### 4.3 Wire-frame example

A complete bulk-write frame with `sleep_type = 1 (Custom1)` and the
other 11 fields at illustrative defaults:

```
A5 22 19 2B 00 F7 02 02 55 00
   04 01 01      ← sleep_type = 1 (gate unlocked)
   05 01 01      ← quick_clean_enabled
   06 02 05 00   ← quick_clean_minutes  (LE16 = 5)
   07 01 03      ← quick_clean_fan
   08 01 01      ← white_noise_enabled
   09 02 2D 00   ← white_noise_minutes  (LE16 = 45)
   0A 01 01      ← white_noise_fan
   0B 01 05      ← sleep_fan            (5 = auto)
   0C 02 E0 01   ← sleep_minutes        (LE16 = 480)
   0D 01 01      ← daytime_enabled
   0E 01 02      ← daytime_fan_mode
   0F 01 01      ← daytime_fan_level
```

`<len>` byte `0x2B` = 43 bytes total minus the 6-byte fixed framing
header equals the 39 payload bytes of klv_pack output.

### 4.4 Tag `0x04` gate behavior

On-device writes against MCU FW 2.0.0 verified this behavior
empirically:

* When the bulk-write frame contains `tag=0x04 value=0x00`, the MCU
  applies *only* the `0x04` change to status TLV `0x18`. The MCU
  silently drops the writes to tags `0x05..0x0F`. It returns the
  standard `0x12` ACK. The next status push shows the original values
  for the other 11 fields.
* When `tag=0x04 value != 0x00`, the MCU applies all 12 writes. The
  observed non-zero values are `0x01` and `0x02`. They correspond to
  "Custom1" and "Custom2" in the stock app.

Thus, a client implementation that exposes the cluster fields as
writable entities must do one of these:

1. Pre-set `tag=0x04` to a non-zero value before it writes any other
   cluster field, or
2. Show the gate to the user (for example, as a writable select).
   Document that other cluster edits do not persist when
   `tag=0x04 = 0x00`.

### 4.5 Storage model

The MCU exposes a single shared field set, **not per-preset slots**.
The status push shows this:

* A write of a non-Default `tag=0x04`, then new values for tags
  `0x05..0x0F`, updates the related status TLVs `0x18..0x23`.
* A later write of `tag=0x04 = 0x00` sets status TLV `0x18` to zero.
  Status TLVs `0x19..0x23` do not change. A switch back to the same
  non-Default `tag=0x04` value does not restore "remembered"
  per-preset values. TLVs `0x19..0x23` continue to show the last
  written values.

Thus, the `tag=0x04` byte is an active-profile label, not a slot
selector. The observable state of the firmware has no per-preset
storage.

### 4.6 Coexistence with `setAutoMode*` on the same CMD byte

An older multi-TLV builder for auto-mode preferences uses the same
CMD `02 02 55`. Its function entry is `0x42007512` and its dispatcher
key is `0x5502`. This is the annotated disassembly of its klv_pack
sequence:

```
;  --- function prologue: stash caller args ---
42007512:  c.addi16sp sp, -80
42007516:  c.swsp     a0, 12(sp)              ; sp+12 = auto_mode byte
4200751a:  sh         a1, 10(sp)              ; sp+10..sp+11 = room_size LE16

;  --- klv_pack #1: writes {0x02, 0x01, mode} ---
42007538:  c.addi4spn a4, sp, 12               ; value_ptr = sp+12
4200753a:  c.li       a3, 1                    ; len = 1
4200753c:  c.li       a2, 2                    ; tag = 0x02 (local namespace)
4200753e:  addi       a1, zero, 40             ; buf_size = 40
42007542:  c.addi4spn a0, sp, 24               ; buf = sp+24
42007544:  jal        0x4200b568               ; klv_pack

;  --- klv_pack #2: writes {0x03, 0x02, lo, hi} ---
42007556:  addi       a4, sp, 10               ; value_ptr = sp+10 (room_size)
4200755a:  c.li       a3, 2                    ; len = 2
4200755c:  c.li       a2, 3                    ; tag = 0x03 (local namespace)
4200755e:  c.add      a0, a5                   ; buf = original + first_write_size
42007560:  jal        0x4200b568               ; klv_pack

;  --- dispatcher call ---
4200756a:  c.lui      a0, 0x5
42007574:  addi       a0, a0, 1282 # 0x5502    ; key = 0x5502 → CMD 02 02 55
42007578:  jal        0x42006e46
```

The auto-pref builder writes local tags `0x02` and `0x03`; the
bulk-prefs builder (`0x420075a6`) writes local tags `0x04..0x0F`. The
two namespaces are disjoint. Thus, both subsystems can share the same
CMD byte. The MCU parser dispatches on the tag IDs in the `02 02 55`
payload. It applies changes selectively for each tag.

This explains a result for an ESPHome component that already
implements `setAutoMode*` writes against `CMD 02 02 55`. That
component can also add a bulk-preferences SET against the same CMD
byte. There is no conflict, because the local-tag namespaces never
overlap.

---

## 5. SET tag ↔ status TLV mapping

The 12 local tags in the bulk write correspond to the 12 status TLVs
that the MCU pushes for the four cluster subsystems. The mapping is
monotonic: **`set_tag = status_tlv − 0x14`**. The field lengths are
exactly the same.

| SET tag | Length  | Status TLV | Field                       |
|---------|---------|------------|-----------------------------|
| `0x04`  | 1 B     | `0x18`     | sleep_type (gate, §4.4)     |
| `0x05`  | 1 B     | `0x19`     | quick_clean_enabled         |
| `0x06`  | LE16    | `0x1A`     | quick_clean_minutes         |
| `0x07`  | 1 B     | `0x1B`     | quick_clean_fan             |
| `0x08`  | 1 B     | `0x1C`     | white_noise_enabled         |
| `0x09`  | LE16    | `0x1D`     | white_noise_minutes         |
| `0x0A`  | 1 B     | `0x1E`     | white_noise_fan             |
| `0x0B`  | 1 B     | `0x1F`     | sleep_fan                   |
| `0x0C`  | LE16    | `0x20`     | sleep_minutes               |
| `0x0D`  | 1 B     | `0x21`     | daytime_enabled             |
| `0x0E`  | 1 B     | `0x22`     | daytime_fan_mode            |
| `0x0F`  | 1 B     | `0x23`     | daytime_fan_level           |

Cluster grouping (organisational only; the protocol does not enforce
it):

* Sleep: `0x04` (type) + `0x0B` (fan) + `0x0C` (minutes)
* Quick-clean: `0x05` (enabled) + `0x07` (fan) + `0x06` (minutes)
* White-noise: `0x08` (enabled) + `0x0A` (fan) + `0x09` (minutes)
* Daytime: `0x0D` (enabled) + `0x0E` (mode) + `0x0F` (level)

Within each cluster, the field order is `enabled / fan / minutes` for
the three audio-and-air clusters and `enabled / mode / level` for the
daytime cluster.

---

## 6. CMD `02 05 55` (key `0x5505`) — analyzed, orthogonal to preferences

This CMD was a candidate for the sleep-preferences SET before the
analysis identified the bulk-write at key `0x5502` (§4). This section
documents it so that a future contributor can recognise the channel.
That contributor then does not have to walk through the analysis again.

For the gap-analysis context, refer to
[`MCU_2.0.0_baseline.md` §5.2](./MCU_2.0.0_baseline.md#52-cmd-02-05-55--orthogonal-channel).
It shows how this CMD fits into the broader inventory of MCU commands
that the component does not use yet.

### 6.1 Site A — function `0x4200726e`, dispatcher call at `0x420072b0`

The function builds a single-TLV payload, then dispatches:

```
;  --- prologue ---
4200726e:  c.addi16sp sp, -80
42007274:  c.swsp     a0, 12(sp)              ; sp+12 = caller's a0 byte

;  --- klv_pack (only one call): writes {0x01, 0x01, byte} ---
4200728e:  c.addi4spn a4, sp, 12               ; value_ptr = sp+12 (the byte)
42007290:  c.li       a3, 1                    ; len = 1
42007292:  c.li       a2, 1                    ; tag = 0x01
42007294:  addi       a1, zero, 40
42007298:  c.addi4spn a0, sp, 24
4200729a:  jal        0x4200b568

;  --- dispatcher ---
420072a2:  c.lui      a0, 0x5
420072ac:  addi       a0, a0, 1285 # 0x5505    ; CMD 02 05 55
420072b0:  jal        0x42006e46
```

Wire bytes: `A5 22 <ctr> 07 00 <chk> 02 05 55 00 01 01 <byte>`.

### 6.2 Site B — function `0x42007354`, dispatcher call at `0x4200738c`

The function builds a `{tag=0x03, len=0}` empty-value TLV. In this
firmware family, this is the conventional shape of a query / "report
this field" message:

```
;  --- klv_pack (only one call): writes {0x03, 0x00} — NO value ---
4200736a:  c.li       a4, 0                    ; value_ptr = NULL
4200736c:  c.li       a3, 0                    ; len = 0
4200736e:  c.li       a2, 3                    ; tag = 0x03
42007374:  c.addi4spn a0, sp, 8
42007376:  jal        0x4200b568

420737e:   c.lui      a0, 0x5
42007388:  addi       a0, a0, 1285 # 0x5505    ; CMD 02 05 55
4200738c:  jal        0x42006e46
```

Wire bytes: `A5 22 <ctr> 06 00 <chk> 02 05 55 00 03 00`.

### 6.3 Empirical behavior

On-device frames with the site-A shape (single-byte write at local tag
`0x01`) produce a clean `0x12` ACK from the MCU. But they cause no
change to any status TLV. This includes the 12 preference TLVs at
`0x18..0x23` and the adjacent diagnostic TLVs at `0x16/0x17`. The MCU
recognises the CMD byte and the frame. But a subsystem consumes the
data, and that subsystem does not show its state in the status push.

### 6.4 Hypothesis (based on call-site context, unverified)

Two upstream callers at PCs `0x420010ec` and `0x42001432` call the
site-A function `0x4200726e`. Both callers:

* Increment a counter at DRAM `0x3fc9d7a4` immediately before the call.
* Memcpy a 20-byte struct in the same basic block.
* Live in a compilation unit whose DROM string-pool region contains
  the literals `Read air filter info fail`, `filter dust percent`,
  `filter use time = %d`, `Create filter timer fail!!!`, and
  `filter algorithm version = 0x%04x`.

The "increment counter → memcpy struct → emit single-byte report"
pattern matches a periodic filter-usage report channel. The adjacent
filter-related string constants make that association stronger. But
the analysis did not trace any caller of `0x4200726e` to completion.
It also did not extract the contents of the 20-byte struct. Thus, the
"filter monitor channel" association is a hypothesis from
circumstantial call-site context. It does not come from an inspection
of the data that the site actually writes. Independent verification
remains open (for example, a capture of this CMD's emission during a
filter-life event on the stock firmware).

### 6.5 Update from the #272 decompile

The decompile in [#272](https://github.com/tuct/levoit/issues/272)
names the two sites:

* Site A is `purifier_uart_set_filter_state`. Tag `0x01` = 1 turns on
  the Check Filter LED of the panel, and 0 turns it off. The ESP sends
  1 when its own filter life reaches 0 %. This agrees with §6.3: the
  LED state is not in the status push.
* Site B is `purifier_uart_reset_filter`. The empty tag `0x03` resets
  the filter state in the MCU.
* The MCU sends tag `0x03` to the ESP when the panel filter reset is
  pressed.

Thus the CMD is a filter channel, but not a usage report. The stock
ESP calculates the filter life itself. The Vital Pet Pro captures show
the same CMD in both directions (§3.3, note ²). No Vital 100S or 200S
capture shows it yet.

---

## 7. Reproducing the analysis

### 7.1 Tools used

* `esptool image-info` — segment layout and entry-point
* `strings -n 5` — DROM symbol extraction
* `riscv32-esp-elf-objdump -D -b binary -m riscv:rv32 -M no-aliases
  --adjust-vma=0x42000020 /tmp/stock_irom.bin` — IROM disassembly
  (with RV32, the no-aliases option suppresses pseudo-instruction
  expansion, so compiler-emitted patterns are easier to grep)

### 7.2 ESP image segment layout

| Segment | Type             | Vaddr        | File offset | Length    |
|---------|------------------|--------------|-------------|-----------|
| 0       | DROM (`.rodata`) | `0x3C0F0020` | `0x10018`   | `0x21288` |
| 1       | DRAM             | `0x3FC95E00` | `0x312A8`   | `0x03178` |
| 2       | IRAM             | `0x40380000` | `0x34428`   | `0x0BBE8` |
| 3       | IROM (`.text`)   | `0x42000020` | `0x40018`   | `0xE2CA0` |
| 4       | IRAM             | `0x4038BBE8` | `0x122CC0`  | `0x0A1C4` |

The vaddrs match the ESP32-C3 memory layout (DROM at `0x3C0x_xxxx`, DRAM at
`0x3FCx_xxxx`, IRAM at `0x4038_xxxx`, IROM at `0x42xx_xxxx`). The
RISC-V architecture confirms ESP32-C3 specifically (not the older
Xtensa-based ESP32).

### 7.3 Why byte-pattern search alone is unreliable

A literal grep for `02 XX 55` byte triples in the image is **not** a
reliable signal to identify CMD-byte usage. The compiler does not
store the CMD-bytes constants as literal byte triples. It emits them
with paired `c.lui` + `addi` instructions. These load a 12-bit
immediate into the upper half of `a0`, then add the lower half.
Of all 32 possible `02 XX 55` triples in the image:

* `02 04 55` (display) and `02 11 55` (light detect) never appear as
  contiguous byte triples at all.
* `02 02 55` (auto pref) appears 2×, both times in non-code data.

To locate a CMD usage:

1. Search the disassembly for the related `0x55XX` immediate that
   follows an `addi a0, a0, <imm>` after a `c.lui a0, 0x5`.
2. Walk backward through the call site to identify the function entry.

### 7.4 Caveat: dispatcher call-site count is not a reliable identifier

Matching by dispatcher call-site count alone is unreliable. The
bulk-prefs SET at key `0x5502` has a single call site (`0x420075a6`).
But key `0x5505` has two (`0x4200726e` + `0x42007354`). A superficial
multiplicity heuristic would have favored the wrong key. This
heuristic assumes that a "set" handler appears at the same frequency
as related "set" / "get" pairs elsewhere in the dispatcher. Do not
rely on call-site counts. Cross-reference the `klv_pack` signatures
(§2.2) and the string-pool symbols (§8.3) instead.

---

## 8. Address reference

### 8.1 Function entries

| PC           | Function                                                       |
|--------------|----------------------------------------------------------------|
| `0x42006e46` | UART send dispatcher (key in `a0`)                             |
| `0x4200b568` | `klv_pack` TLV serializer                                      |
| `0x42007512` | auto-pref multi-TLV builder (key `0x5502`, tags 0x02+0x03)     |
| `0x420075a6` | **bulk-preferences SET (key `0x5502`, tags 0x04..0x0F)**       |
| `0x4200726e` | `0x5505` site A — single-byte write at local tag `0x01`        |
| `0x42007354` | `0x5505` site B — empty-value query at local tag `0x03`        |
| `0x42021024` | heap-alloc trampoline (tail-calls to `0x40390e92` in IRAM)     |
| `0x420113ca` | message-queue poster (downstream of dispatcher)                |
| `0x40390e92` | heap allocator implementation (IRAM)                           |

### 8.2 Dispatcher call sites by key

(All keys go through the `0x42006e46` dispatcher. This table repeats
data from §3.3 for easier navigation.)

| Key      | Call-site PCs                                          |
|----------|--------------------------------------------------------|
| `0x5502` | `0x420070b2`, `0x42007574`, `0x42007722`               |
| `0x5503` | `0x42007120`                                           |
| `0x5504` | `0x42007198`                                           |
| `0x5511` | `0x42007796`                                           |
| `0x5140` | `0x42007322`                                           |
| `0x5141` | `0x420073f2`                                           |
| `0x5104` | `0x4200745a`                                           |
| `0x5105` | `0x420074e4`                                           |
| `0x5107` | `0x420077d0`                                           |
| `0x5501` | `0x42007818`                                           |
| `0x5505` | `0x420072ac` (site A), `0x42007388` (site B)           |
| `0x550a` | `0x4200793a`                                           |

### 8.3 DROM string-pool symbols

`strings -n 5` on segment 0 identified these symbols. The analysis did
**not** pinpoint all the function entries behind the named symbols.
The symbols themselves are reference markers in the data segment.

| Symbol                                  | File offset | Vaddr        |
|-----------------------------------------|-------------|--------------|
| `sleepPreferenceType`                   | 72,904      | `0x3C0F1CD0` |
| `duringSleepSpeedLevel`                 | 73,480      | `0x3C0F1F10` |
| `duringSleepMinutes`                    | 73,572      | `0x3C0F1F6C` |
| `purifier_bypass_set_sleep_preference`  | 74,308      | `0x3C0F224C` |
| `setSleepPreference`                    | 74,524      | `0x3C0F2324` |
| `alterSleepModePreference`              | 76,136      | `0x3C0F2970` |
| `enterSleepMode`                        | 76,180      | `0x3C0F299C` |
| `purifier_uart_set_sleep_preference`    | 79,120      | `0x3C0F3518` |
| `insleep_minutes`                       | 81,600      | `0x3C0F3EC8` |
| `insleep_fanlevel`                      | 81,632      | `0x3C0F3EE8` |
| `alterAutoModePreference`               | 76,100      | `0x3C0F294C` |
| `setAutoPreference`                     | 74,440      | `0x3C0F22D0` |
| `purifier_uart_set_auto_preference`     | 78,840      | `0x3C0F3400` |

In this image, the GCC `-fmerge-strings` optimisation pools shorter
strings as suffixes of longer ones. Thus, multiple `ESP_LOG` sites can
legitimately reference mid-string offsets. These offsets can land
inside larger symbols that other code uses. Symbol presence alone does
not identify the function. The byte-store sequence at each call site
is the authoritative signal.

---

## 9. Open uncertainties

* The analysis did not fully trace the dispatcher (`0x42006e46`)
  downstream of its queue post. A different task consumes the 24-byte
  routing struct that the dispatcher produces. The analysis did not
  disassemble the wire-frame assembly logic on that side. For every
  identified key, frames from the ESPHome component's
  `build_levoit_message()` helper are byte-identical to the frames
  that the stock firmware emits. Empirical checks against fan / auto /
  display / light-detect / child-lock writes verified this. This
  strongly suggests that the key + payload pair fully describes the
  wire shape. But this document does not reverse-engineer the
  downstream task.
* The "single shared store" conclusion for the bulk-prefs storage
  model (§4.5) comes from the observable status push state across
  consecutive writes. It does not come from locating and reading the
  underlying RAM data structure. An exhaustive scan of MCU RAM around
  the time of preset switches can possibly find per-preset slots that
  the status push does not show. The analysis did not do this scan.
* This document records CMD `02 05 55` (key `0x5505`, §6) as
  orthogonal to the preference subsystem. The #272 decompile names it
  the filter LED and filter reset channel (§6.5). A Vital 100S or 200S
  capture of a panel filter reset and of the 0 % LED can confirm it
  and close this open question.
* The #272 decompile names the keys `0x5104`, `0x5105`, `0x5107`,
  `0x5141`, `0x5144` and `0x550a` (§3.3). No capture in this
  repository shows these frames. They are factory and test commands,
  and the component does not need them.

---

## Footer

| Item                            | Value                                                  |
|---------------------------------|--------------------------------------------------------|
| Stock ESP firmware              | `VS_WFON_APR_LAP-V201S-AEUR_OFL_EU` v1.3.0-rc1         |
| Stock firmware compiled         | 2025-03-25                                             |
| Stock firmware ESP-IDF          | dc489539                                               |
| SoC architecture                | ESP32-C3 (RISC-V RV32, single-core)                    |
| MCU firmware verified against   | 2.0.0                                                  |
| Protocol verification date      | 2026-05-20                                             |
| Compiler version                | not directly observable from the image                 |
