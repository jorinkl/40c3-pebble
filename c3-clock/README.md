# 40C3 Clock

A minimal analog watchface for the **40th Chaos Communication Congress (40C3)**,
built with the Pebble SDK for **Pebble Time 2 (emery)** and
**Pebble Time (basalt)**.

The green 40C3 logo from the official styleguide sits in the centre of the
dial; the hands run on top of it.

## Design

Everything is derived from the official 40C3 styleguide
(<https://events.ccc.de/congress/2026/infos/styleguide/>):

| Styleguide | Value | On the watch (64-colour palette) |
|---|---|---|
| Dark | `#031202` | black (below the palette resolution) |
| Primary green | `#75B54B` | `GColorMayGreen` – logo, minute ticks |
| Neutral | `#DFEED5` | white – hands, hour markers |

- **Logo**: official `40C3_Logo_0.svg` (CC0), rasterised with ImageMagick and
  downscaled to 130×170 px (emery) and 90×118 px (basalt). The source SVG is
  kept in `assets/` for reproducibility.
- **Dial**: thin dark-green ring at the rim with short 12 markers; quarter-hour
  markers are neutral, the rest green. The markers leave room for the oversized
  logo, which nearly touches them (≈2 px clearance).
- **Hands**: neutral fill with a black outline so they stay readable on top of
  the logo. The hour hand is shorter (55 % of the radius) and thicker than the
  minute hand (85 %).
- **Power**: `MINUTE_UNIT` tick timer – no per-second redraw, no floating point.

## Build

```sh
pebble build
# -> build/c3-clock.pbw  (contains both emery and basalt)
```

## Run in the emulator

```sh
pebble install --emulator emery
pebble install --emulator basalt
pebble screenshot --no-open --emulator emery screenshot_emery.png
pebble screenshot --no-open --emulator basalt screenshot_basalt.png
```

## Verified

- Hand angles match the emulator clock (minute ±1°, hour ±1° from rasterisation).
- Nothing clipped: 2–3 px side margin, 14–17 px top/bottom margin.
- Heap: 14,456 B used / 0 B leaked (emery), 8,276 B used / 0 B leaked (basalt)
  after repeated installs; no errors in the logs.

## Files

```
src/c/main.c              watchface implementation
resources/images/         rendered logo bitmaps
assets/40C3_Logo_0.svg    official logo source (CC0)
screenshot_emery.png      emery screenshot (200×228)
screenshot_basalt.png     basalt screenshot (144×168)
3x_screenshot_*.png       3× nearest-neighbour enlargements
```

## Credits

Logo, colours and style guidance: 40C3 design team, CC0 1.0.
Fonts Jersey 10 / Hack from the styleguide package are not bundled here because
the face does not draw text.
