# NOTES

## Issues

### database.rules.json
- [ ] Security rules defined as public

### `./src/main.cpp`
- [ ] Fix secrets hardcoded
- [ ] SSL client skips certificate verification
- [x] `SENSOR_INTERVAL` should be 15s for production
- [ ] Missing logic for MFRC522, BMP280 modules not found
- [ ] Invert `bmpAvailable` for readability
- [x] Optimal `delay()` value for main loop
- [x] Use DHT22 for temperature
- [x] Instant Blynk updates for crtical events (bottle removed, fire detected)
- [ ] If Wi-Fi disconnects after first connect, it doesn't reconnect
- [ ] Bottle presence changing randomly - might be because IR sensors not present

### `./public/app.js`
- [ ] Fix secrets hardcoded
- [ ] Anyone with the URL can grant/revoke access
- [ ] `lastModifiedAt` timestamp defaults to Asia/Colombo

### `./public/styles.css`
- [ ] Fix `font-family` choice

## To-dos
- [ ] Better logging for firmware and backend
- [ ] Better Blynk dashboard

## Longterm
- [ ] Might want to migrate to Fireabase fully