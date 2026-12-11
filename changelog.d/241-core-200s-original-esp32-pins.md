[levoit-core][fix] Core 200S original ESP32 pins
The Core 200S configs for the original ESP32 now use rx GPIO16 / tx GPIO17, which every unit flashed on its own module has needed (#60, #240); the old GPIO17 / GPIO16 came from a XIAO install.
