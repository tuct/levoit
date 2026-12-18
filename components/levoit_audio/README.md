# levoit_audio — ESPHome component for Sprout I2S audio

This component plays white noise MP3 files from the ESP32 `assets` SPIFFS partition through the onboard I2S amplifier (NS4168 / MAX98357A).

## Dependencies

The component requires one vendored single-header decoder. The repository does not contain it (gitignored). Download it one time:

```bash
cd components/levoit_audio
mkdir -p vendor

# MP3 decoder
curl -L https://raw.githubusercontent.com/mackron/dr_libs/master/dr_mp3.h -o vendor/dr_mp3.h
```

`esp_spiffs.h` is part of ESP-IDF. You do not have to download it.

## Configuration

```yaml
external_components:
  - source:
      type: local
      path: ../../components
    components: [levoit_audio]

levoit_audio:
  bclk_pin: 5        # I2S bit clock
  lrclk_pin: 18      # I2S word select / LR clock
  dout_pin: 17       # I2S serial data out
  amp_enable_pin: 19 # Amplifier enable / SD pin
  sounds:            # Up to 6 names; auto-maps index → 100001.mp3, 100002.mp3, …
    - "Summer Rain"
    - "Gentle Sea Wave"
    - "Sound 03"
```

## API (callable from ESPHome lambdas)

```cpp
levoit_audio_play(uint8_t index, bool loop = false);  // non-blocking
levoit_audio_stop();
levoit_audio_set_loop(bool loop);
levoit_audio_set_volume(uint8_t vol);  // 0–255
levoit_audio_is_playing();             // bool
levoit_audio_sound_count();            // size_t
levoit_audio_sound_name(size_t index); // const char*
```

## Notes

- The component supports only MP3 files. It does not support OGG/Vorbis. The ESP32 (no PSRAM) does not have sufficient free heap for the stb_vorbis codebook state (approximately 200–300 KB).
- The component streams MP3 frame-by-frame with dr_mp3. It does not require a large heap allocation.
- Playback runs on a background FreeRTOS task (8 KB stack, priority 5). It does not block the ESPHome main loop.
- Mono output: the component mixes stereo sources down before it writes to I2S.
- A call to `levoit_audio_play()` during playback stops the current track first. Then it starts the new one.
- ESP-IDF's `spiffsgen.py` builds the SPIFFS image (no extra pip install). Under PlatformIO (ESPHome before 2026.11), `build_assets.py` runs it.
  Under the native toolchain (2026.11 and later), ESP-IDF itself builds the image as `assets.bin` in the build folder. Both take the MP3s from the device's `data/` that fit the `assets` partition.
- The component adds the `esp_driver_i2s` and `spiffs` IDF components and the `vendor/` include path itself.
