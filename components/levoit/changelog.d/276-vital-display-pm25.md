[levoit-vital][fix] Vital 100S / 200S status
the Vital 200S display switch follows the display setting (TLV `07`), so it no
longer turns off in sleep mode ([baseline](../../docs/MCU_2.0.0_baseline.md)). On both
models, a PM2.5 of `0xFFFF` keeps the last reading (#272).
