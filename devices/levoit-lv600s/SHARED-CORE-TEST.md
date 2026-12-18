# LV600S shared-core hardware verification

Use an EU LUH-A602S-WEUR with MCU 1.0.56 and the original ESP32-SOLO-1C.
Record the source commit, ESPHome version, MCU version and test result for
each row. The capture set under [uart/](uart/README.md) provides the baseline.

For an existing secure installation, build with its previous partition table,
device identity, encrypted API/OTA credentials and setup recovery profile.
Before you upload:

1. Compare the partition table with the running firmware.
2. Verify access through the encrypted API of the running firmware.
3. Check the SHA-256 of the trial image and the known-good rollback image.

Use the authenticated OTA path. Run the tests with the appliance reassembled.
Keep the tank filled, except during the water and tank checks.

| Step | Action and expected result |
|---|---|
| Boot and standby | Confirm MCU version, humidity, temperature, tank and fault status. The device stays off and the display stays dark. With no timer, duration and remaining both show **Off**. |
| Power, mode and mist | Switch on from the HA panel. Verify the physical display and the reported power. Try Manual, Auto (Humidity) and Sleep. Select a mist level in Auto, and again from standby. Check that the fan enters Manual and reports the confirmed level. Test one level through the ESPHome fan and one through the HA panel. |
| Warm mist and display | With the unit running in Manual, select warmth 0–3. Then toggle the display. Check confirmed entities and the physical indicators. Check that Sleep blanks the display. |
| Target humidity | In Manual, save a target of 66%. Switch to Auto. Verify that the MCU reports 66%. Repeat from the appliance buttons. After the test, restore the original setpoint. |
| Startup presets | In standby, save warmth 2 and a 1-minute timer. Select mist level 5 on the fan or the panel. Confirm that the device powers on in Manual and applies the settings. Check that the timer runs one time and ends in standby. |
| Timer cancellation | With the unit running, start a timer. Verify the duration/countdown. Set the minutes control to 0. Both timer entities show Off after the MCU report. Also clear a queued timer when the unit is still in standby. |
| Water, tank and stale status | In standby, remove the tank and insert it again. Then test with an empty tank. Check the HA indicators. Verify that unsafe writes are blocked. Refill the tank and confirm that normal controls return. The host test also covers failures caused by lost UART status. |
| Return to baseline | Restore the previous firmware and settings after the trial. Confirm encrypted API access and basic controls again. Review the HA registry for matching existing entity names and IDs. |

Do the physical factory reset as a separate test with the setup credentials
at hand. Keep any raw captures and build artifacts private.
