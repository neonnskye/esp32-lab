# NOTES

## Issues

### database.rules.json
- [ ] Security rules defined as public

### `./src/main.cpp`
- [ ] Fix secrets hardcoded
- [ ] SSL client skips certificate verification
- [x] `SENSOR_INTERVAL` should be 15s for production
- [ ] Better logging for when MFRC522, BMP280, DHT22, IR modules not found
- [ ] Invert `bmpAvailable` for readability
- [x] Optimal `delay()` value for main loop
- [x] Use DHT22 for temperature
- [x] Instant Blynk updates for crtical events (bottle removed, fire detected)
- [ ] If Wi-Fi disconnects after first connect, it doesn't reconnect
- [ ] Blynk widget for RFID status only updates title (not value)
- [ ] Variable names for IR #3 swapped with #2 but still works

### `./public/app.js`
- [ ] Fix secrets hardcoded
- [ ] Anyone with the URL can grant/revoke access
- [ ] `lastModifiedAt` timestamp defaults to Asia/Colombo

### `./public/styles.css`
- [ ] Fix `font-family` choice

## To-dos
- [ ] Better logging for firmware and backend
- [ ] Better Blynk dashboard
- [x] Update Blynk + sensor for RFID access events
- [x] Make Blynk writes more readable (use pin variables)

## Longterm
- [ ] Might want to migrate to Fireabase fully