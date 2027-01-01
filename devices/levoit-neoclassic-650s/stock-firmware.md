# LUH-N651S-WUS stock firmware notes

Static analysis of one application slot of an ESP32-C3-SOLO-1 (rev v0.4, 4 MB flash, Secure Boot and Flash Encryption
off). Slot ota_1, flash offset `0x190000`, size `0x180000`, built 2026-08-17 11:52:41, ESP-IDF `dc489539`.
SHA-256 of the slot: `fd93ded467bba85edc93a19d446aebfb64207ad4af0a4d3c3faa2eca4478fb50`. The other slot, ota_0, was
built 2026-01-27. This repo does not include the firmware. A full backup also holds Wi-Fi credentials and cloud keys.

Segments: DROM `0x3c0e0020`, IROM `0x42000020`, IRAM `0x40380000`, DRAM `0x3fc95e00`, gp `0x3fc96600`. Function names
come from the `__func__` strings that the code passes to its log call at `0x4201b93c`, not from symbols.

| Function | Address | What it settles |
|---|---|---|
| `vesync_uart_init` | `0x42018c60` | RX 18, TX 19, 115200, from `0x3fc95e30`; nothing writes to them |
| frame encoder | `0x42019e8e` | `A5 ctl seq len chk` |
| `vesync_uart_send_data` | `0x42018490` | ctl byte; an ACK repeats the last sequence number received |
| `vesync_uart_send_timeout_cb` | `0x42018814` | 2000 ms, three repeats |
| `vesync_klv_set` / `_get` | `0x42011342` / `0x420114ce` | tag-length-value |
| `humidifier_uart_set_power` | `0x42008c3c` | `5000` |
| `humidifier_uart_set_wifi_led` | `0x42008b58` | `5018` |
| `humidifier_uart_set_timer` | `0x42008cac` | `5019` |
| `humidifier_uart_set_tgt_humidity` | `0x42008d1a` | `5536`, 20 to 90 |
| `humidifier_uart_set_display` | `0x42008dc6` | `500F` |
| `humidifier_set_uart_mode` | `0x42008e46` | `5532` |
| `humidifier_uart_set_mist_lvl` | `0x42008f34` | `5533` |
| `humidifier_uart_query_mcu_status` | `0x4200909c` | `5531` |
| `humidifier_uart_set_auto_preference` | `0x4200e51e` | `5537` |
| night light / its switch | `0x4200e5b4` / `0x4200e706` | `550B` / `550D` |
| `humidifier_uart_reset_clean_reminder` | `0x4200ebc6` | `5565` |
| `humidifier_start_scene_mode` / `_stop_` / `_pause_` | `0x4200d436` / `0x4200d0dc` / `0x4200d3b4` | order of the scene commands |
| `humidifier_uart_set_scene_mode` | `0x4200e75a` | `5560` |
| `humidifier_uart_restore_mode_before_scene` | `0x4200ea40` | `5561` |
| `humidifier_uart_scene_start_end_ctrl` | `0x4200ec3a` | `5566` |
| `humidifier_scene_update_handle` | `0x4200ecb8` | `5562`, `5563` |
| `humidifier_uart_data_handle` | `0x42009380` | messages from the MCU |
| `humidifier_update_dev_status` | `0x4200852c` | status tags 00 to 11 |
| `humidifier_update_dev_private_status` | `0x4200e098` | status tags 13 to 2B |
| error bits to app codes | `0x42009a72` | tag 2B |
| app handlers | table at `0x3fc95f60` | what the app can call, and when it is refused |

## How the frames were checked

The command builders and the frame encoder were run in an emulator (Unicorn, RV32) with memset, memcpy, malloc and the
log call replaced. Their output is the frame table in [PROTOCOL.md](PROTOCOL.md). The host tests compare this
component's frames with it byte for byte. Two made-up status frames went through the stock decoder in the same way, and
the host tests expect the values that it stored.

## What the stock ESP does that this component does not

- Schedules, device triggers, history and the app's messages.
- The app's own scenes, with their mist, light and end action, and the pause. Here are only the three light courses
  (wake-up, sleep aid, rhythm), with the mist as it is.
- A timer that switches the unit **on**.
- It resets the cleaning reminder by itself after it reported it. Here it is a button.
- Total working time.
- Wi-Fi setup on the 5 s power hold, and the factory reset on the 15 s one.
