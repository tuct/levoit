[levoit-humidifiers][fix] Superior 6000S
drive `BinarySensorType::FILTER_LOW` from MCU tag `0x17` (< 5%) instead of the
ESP CADR estimate, and enable `has_mcu_filter_reset()` so `reset_filter_stats`
sends `02 44 55` (`protocol_sheet_1.0.5.txt` c21)
