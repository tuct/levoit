[levoit-humidifiers][fix] Superior 6000S
drive `filter_low` from MCU filter life (tag `0x17` < 5%) instead of the ESP
CADR estimate, and send the MCU filter reset command (`02 44 55`,
`protocol_sheet_1.0.5.txt` c21) from the reset filter stats button
