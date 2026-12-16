[levoit-humidifiers][fix] Superior 6000S
send the five expiry zero-timer frames at 1-second intervals instead of
60-second intervals, so the timer clears and sends `setDeviceOFF` in ~5 seconds
rather than 5 minutes late (discussion #78)
