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
| `boot.txt` | 209 s | Start of the listener and the MCU; the first frame of the original module comes at 90.2 s; pairing with a long push of the power key (141.8 s); connection to the VeSync app (192.5 s). 172 frames, every checksum valid |
