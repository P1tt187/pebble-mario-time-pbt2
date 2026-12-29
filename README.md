# Mario Time for PBT2

A Pebble watchface inspired by the original [pebble-mario](https://github.com/ClusterM/pebble-mario) watchface by Denis Dzyubenko / ClusterM (color mod by Alexey Avdyukhin). This is an independent recreation for modern Pebble SDK 4.x, written in C on the watch and PebbleKit JS with the platform's built-in data plugins.

![Mario Time preview](preview_emery.gif)

## Supported platforms

Runs on all 7 Pebble platforms, including the round models:

| Platform | Model | Shape |
| --- | --- | --- |
| `emery` | Pebble Time 2 | rectangular, 200x228 |
| `gabbro` | Pebble Time Round 2 | round |
| `chalk` | Pebble Time Round | round |
| `basalt` | Pebble Time / Time Steel | rectangular |
| `diorite` | Pebble 2 / 2 HR | rectangular (B/W) |
| `aplite` | Pebble / Pebble Steel | rectangular (B/W) |
| `flint` | Pebble 2 Duo | rectangular (B/W) |

![Round support (chalk)](preview_chalk.gif)

## Features

- Four large Mario blocks showing the time, with drop shadow and maroon digits.
- Minute rollover animation: the character jumps, bumps the blocks, the old digits rise and the new digits drop into place (~420 ms).
- Four backgrounds that change with the time of day (day, night, underground, castle) — or pick one manually.
- 7 selectable characters: Mario, Luigi, Bowser, Peach, Toad, Yoshi, Wario (or random on background change).
- Weather icon and temperature from the watch/phone weather data (`weather/location`), with day/night icon variants and Celsius/Fahrenheit via `preferences/units`.
- Watch battery, phone battery (from `phone/phone_state`), and a phone-disconnected indicator.
- Wipe/tap toggles between weather and phone battery when both are enabled.
- Optional vibration on disconnection and on the hour.
- Bundled configuration page (`src/pkjs/config.html`) — no Clay, no API key, no direct network access required.

## Characters and backgrounds

![Characters and backgrounds](preview_showcase.gif)

## Minute-jump animation by platform

| Platform | Jump preview |
| --- | --- |
| `emery` | ![Emery jump](preview_jump_emery.gif) |
| `gabbro` | ![Gabbro jump](preview_jump_gabbro.gif) |
| `chalk` | ![Chalk jump](preview_jump_chalk.gif) |
| `basalt` | ![Basalt jump](preview_jump_basalt.gif) |
| `diorite` | ![Diorite jump](preview_jump_diorite.gif) |
| `aplite` | ![Aplite jump](preview_jump_aplite.gif) |
| `flint` | ![Flint jump](preview_jump_flint.gif) |

## Build and emulate

```bash
pebble build
pebble install --emulator emery
pebble screenshot --no-open --emulator emery screenshot_emery.png
```

The finished PBW is at `build/Mario Time for PBT2.pbw`. To install on a watch, use `pebble install --cloudpebble` (or the Pebble/Rebble app).

## Project layout

| Path | Purpose |
| --- | --- |
| `src/c/main.c` | Watchface rendering, animation timer, settings persistence |
| `src/pkjs/index.js` | Plugin subscriptions, config messages, AppMessage bridge |
| `src/pkjs/config.html` | Bundled settings UI |
| `resources/images/` | Backgrounds, sprites, blocks, battery and weather icons |
| `resources/fonts/` | `Gamegirl.ttf` (clock digits) and `emulogic.ttf` (date) |
| `tools/` | Sprite generators / B/W outline helper scripts |

## Notes

- Weather and phone battery data come from the phone's built-in Pebble data providers (no separate companion app needed). In the emulator these fall back to persisted/default values.
- Weather data is cached on the watch for up to three hours.

## Credits

- Original watchface concept: [pebble-mario](https://github.com/ClusterM/pebble-mario) by [Denis Dzyubenko (ClusterM)](https://github.com/ClusterM) (GPLv2+), color mod by Alexey Avdyukhin. This project is an independent reimplementation for SDK 4.x and is not affiliated with the original authors.

## License

This project is licensed under the **GNU General Public License v2.0 or later (GPL-2.0-or-later)**. See [`COPYING`](COPYING).

It is based on / inspired by [pebble-mario](https://github.com/ClusterM/pebble-mario) (GPLv2+): Copyright (C) 2013 Denis Dzyubenko, Copyright (C) 2015 Alexey Avdyukhin. Some assets (Mario/Bowser/Luigi sprites and icons) were taken from that project and remain under GPLv2+.

The bundled fonts (`Gamegirl Classic`, `Emulogic` by ck! / freakyfonts.de) are third-party fonts with their own license terms (not GPL); see the font metadata.
