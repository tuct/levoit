[levoit][fix] Builds on ESPHome 2026.12
the light platform (Sprout LED ring, OasisMist night light) failed to compile on 2026.12, which declares `add_effects()` only with `USE_LIGHT_EFFECTS`; the platform now sets it for the Breathing effect
