[levoit-core][fix] Core 200S
the answer to a `01 61 40` status query is decoded, so a config that sends this
query gets the right state back after a command the MCU never got. The component
does not send it by itself. Frames in
[`startup.txt`](../../devices/levoit-core200s/uart/startup.txt)
