[← Back to ESPHome Projects](../README.md)

# ESPHome Components 

Collection of custom ESPHome components developed for various projects.

* [Levoit](./levoit) – Generic Levoit ESPHome component. It supports the Core (200/300/400/600), Vital (100/200), Everest Air, and Sprout series. Features:
  * UART communication
  * Fan + presets
  * Filter tracking
  * Air-quality sensors
  * Auto modes
  * Multi-entity support
* [Philips / MUJI](./philips) – ESPHome component for Philips-made (Versuni) MUJI 600-series purifiers (AC0650 / AC0651). It uses their `FE FF` binary UART protocol. It works much like the Levoit component. Features:
  * Fan
  * Filters
  * PM2.5
  * Allergen index
  * Auto mode
  * MCU version
* [levoit_audio](./levoit_audio) – I2S audio playback for the Levoit Sprout. It streams white-noise MP3s from the ESP32 SPIFFS `assets` partition (NS4168 / MAX98357A). It needs a vendored `dr_mp3.h` (refer to its README).

