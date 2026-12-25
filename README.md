# Mario Time for PBT2

A recreation of the **Mario Time Watchface** for the Pebble Time 2 (`emery`, 200×228, 64 colors) using Pebble SDK 4.44, C on the watch and PebbleKit JS with the platform's built-in data plugins.

## Features

- Four large Mario blocks showing the time in the original Gamegirl pixel font, with dark drop shadow and maroon digits.
- Minute rollover animation: Mario jumps, bumps the blocks, the blocks and old digits rise, and the new digits drop into place (~420 ms).
- Four procedurally scaled backgrounds that change with the time of day (day, night, underground, castle).
- Selectable character: Mario, Luigi or Bowser.
- Weather icon and temperature from the `weather/location` platform plugin, with day/night icon variants and Celsius/Fahrenheit conversion via `preferences/units`.
- Phone battery from the `phone/phone_state` plugin, watch battery, and a phone-disconnected indicator.
- Wipe/tap toggles between weather and phone battery when both are enabled.
- Optional vibration on disconnection and on the hour.
- Bundled configuration page (`src/pkjs/config.html`) using the platform's `configmessage` channel — no Clay, API key, or direct network access required.

## Build and emulate

```bash
pebble build
pebble install --emulator emery
pebble screenshot --no-open --emulator emery screenshot_emery.png
```

The finished PBW is at `build/Mario Time for PBT2.pbw`. To install on a watch, use `pebble install --cloudpebble` (or the Pebble app).

## Project layout

| Path | Purpose |
| --- | --- |
| `src/c/main.c` | Watchface rendering, animation timer, settings persistence |
| `src/pkjs/index.js` | Plugin subscriptions, config messages, AppMessage bridge |
| `src/pkjs/config.html` | Bundled settings UI |
| `resources/images/` | Backgrounds, sprites, blocks, battery and weather icons |
| `resources/fonts/` | `Gamegirl.ttf` (clock digits) and `emulogic.ttf` (date) |
| `screenshot_emery.png`, `icon_*.png`, `preview_emery.gif` | Emulator captures and marketing assets |

## Notes

- The weather and phone battery plugins are served by the phone companion app; they cannot be exercised in the QEMU emulator, where the face falls back to persisted values and default icons.
- Weather data is cached on the watch for up to three hours.
- Original watchface concept by Denis Dzyubenko; color mod by Alexey Avdyukhin (GPLv2+). This recreation is an independent implementation for `emery`.
