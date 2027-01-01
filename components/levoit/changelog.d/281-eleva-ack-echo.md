[levoit-vital][fix] Eleva 300X
ACKs carry `04 00` and the MCU's sequence as the stock ESP's do, a report's ACK the sequence of the last command, instead of `04 FF` and the ESP's own counter (#272, #274)
