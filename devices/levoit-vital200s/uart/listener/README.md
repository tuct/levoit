[← Back](../../README.md)

# Vital 200S: UART listener captures

These captures come from a Vital 200S with its original module. The
[UART listener](../../../../tools/uart-listener/README.md) recorded them: a
XIAO ESP32-C3 on the pads of the section "Add your own ESP32", RX only. The
original module controlled the device.

Each file has a header, then one frame on each line: time (s since the
listener started), direction, raw bytes.

| Capture | Length | What was done |
|---------|--------|---------------|
| `timer_and_reset.txt` | 1867 s (from 134 s) | The listener run after the one of the other captures. New from 1215 s, all in the app: sleep mode Default (1216 s, 1855 s) and Custom (1840 s); a timer of 1 minute that ends and turns the unit off (1746–1806 s); a timer of 30 minutes, cancelled (1814–1816 s); Quick Clean off and White Noise off (1843 s, 1848 s); filter reset (1865 s). 789 frames, every checksum valid |
| `boot.txt` | 209 s | Start of the listener and the MCU; the first frame of the original module comes at 90.2 s; pairing with a long push of the power key (141.8 s); connection to the VeSync app (192.5 s). 172 frames, every checksum valid |
| `display_light_lock.txt` | 1595 s | The same listener run as the other two, longer. New from 777 s: Auto and Sleep mode (1183–1393 s); display off and on at the panel (1397–1426 s) and in the app (1438–1440 s); light detection on and off in the app (1443–1446 s); child lock in the app (1447–1449 s) and at the panel (1498–1506 s); light detection on, then the sensor covered (1581–1591 s). Merged from three logs. 802 frames, every checksum valid |
| `filter_reset_from_device.txt` | 777 s | The same start as `boot.txt` (the listener ran on), then approximately 9 minutes without a change; PM2.5 rises to 212 and falls (250–470 s); filter reset on the panel (755.4 s). 408 frames, every checksum valid |
| `cmd_from_app_2.txt` | 606 s | Settings changed in the VeSync app, one at a time: speed, mode, display, light detection, child lock and auto preference (30 s to 68 s), sleep mode settings (97 s to 122 s and 544 s to 605 s), power (133 s). 346 frames, every checksum valid. The recorder lost 22 lines |
