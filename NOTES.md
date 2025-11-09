# NOTES

## Issues

### database.rules.json
- [ ] Security rules defined as public

### `./src/main.cpp`
- [ ] Secrets hardcoded
- [ ] SSL client skips certificate verification
- [ ] `SENSOR_INTERVAL` should be 15s for production
- [ ] Missing logic for MFRC522 module not found
- [ ] Invert `bmpAvailable` for readability

### `./public/app.js`
- [ ] Secrets hardcoded
- [ ] Anyone with the URL can grant/revoke access
- [ ] `lastModifiedAt` timestamp defaults to Asia/Colombo

## To-dos
- [ ] Configure GitHub Actions at `./github`
- [ ] Better logging for `./src/main.cpp` and `./public/app.js`
- [x] Optimal `delay()` value for `./src/main.cpp` main loop
- [ ] Fix `font-family` choice in `./public/styles.css`