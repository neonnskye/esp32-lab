# NOTES

## Issues

### database.rules.json
- [ ] Security rules defined as public

### `./src/main.cpp`
- [ ] Secrets hardcoded
- [ ] SSL client skips certificate verification

### `./public/app.js`
- [ ] Secrets hardcoded
- [ ] Anyone with the URL can grant/revoke access
- [ ] `lastModifiedAt` timestamp defaults to Asia/Colombo

## To-dos
- [ ] Configure GitHub Actions at `./github`
- [ ] Better logging for `./src/main.cpp` and `./public/app.js`
- [ ] Optimal `delay()` value for `./src/main.cpp` main loop
- [ ] Fix `font-family` choice in `./public/styles.css`