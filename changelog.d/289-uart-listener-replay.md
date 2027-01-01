[project][fix] UART listener
the history replay is paced to approximately 50 lines/s, as a full history at approximately 160 lines/s lost blocks of 26 and 39 lines over Wi-Fi; `record.py` keeps each line by its number, so a later replay or a second log (`--log` more than one time) fills a gap
