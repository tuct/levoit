[levoit-humidifiers][fix] Superior 6000S
send the five zero-timer frames at 1-second intervals on expiry instead of
waiting 60 seconds each, so the timer clears and powers off in ~5 seconds
rather than 5 minutes late (discussion #78)
