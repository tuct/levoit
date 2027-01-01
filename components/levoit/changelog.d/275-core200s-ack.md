[levoit-core][fix] Core 200S
the ESP now answers each MCU frame with the same ACK as the stock firmware: type
`52`, the MCU's sequence and a trailing `01`, in place of `12` with byte 4 `FF`.
Frames in [`startup.txt`](../../devices/levoit-core200s/uart/startup.txt) (#274)
