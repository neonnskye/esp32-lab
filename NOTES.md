# NOTES

## Issues

### database.rules.json
- [ ] Security rules defined as public

### `./src/main.cpp`
- [ ] Secrets hardcoded
- [ ] SSL client skips certificate verification
- [ ] `SENSOR_INTERVAL` should be 15s for production
- [ ] Missing logic for MFRC522, BMP280 modules not found
- [ ] Invert `bmpAvailable` for readability
- [x] Optimal `delay()` value for main loop
- [ ] Use DHT22 for temperature

### `./public/app.js`
- [ ] Secrets hardcoded
- [ ] Anyone with the URL can grant/revoke access
- [ ] `lastModifiedAt` timestamp defaults to Asia/Colombo

### `./public/styles.css`
- [ ] Fix `font-family` choice

## To-dos
- [ ] Better logging for firmware and backend