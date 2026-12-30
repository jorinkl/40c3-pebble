# 40c3 Clock

A minimal analog watchface for the **40th Chaos Communication Congress (40C3)**,
built with the Pebble SDK for **Pebble Time 2 (emery)** and
**Pebble Time (basalt)**.

![40c3-Watchface Time 2](screenshot_emery.png "Pebble Time 2")

The green 40C3 logo from the official styleguide sits in the centre of the
dial; the hands run on top of it.

## Design

Everything is derived from the official 40C3 styleguide
(<https://events.ccc.de/congress/2026/infos/styleguide/>):

| Styleguide | Value | On the watch (64-colour palette) |
|---|---|---|
| Dark | `#031202` | black (below the palette resolution) |
| Primary green | `#75B54B` | `GColorMayGreen` – logo, minor markers |
| Neutral | `#DFEED5` | white – hands, quarter-hour markers |

- **Logo**: official `40C3_Logo_0.svg` (CC0), rasterised with ImageMagick and
  downscaled to 150×196 px (emery) and 107×140 px (basalt). The source SVG is
  kept in `assets/` for reproducibility.
- **Dial**: the 12 markers sit on the rectangular screen edge (12/3/6/9 in the
  middle of each side, the rest distributed along the edges at their true
  angles); there is no circular ring anymore. Quarter-hour markers are neutral,
  the rest green. The logo nearly touches the 12 and 6 markers (≈2 px).
- **Hands**: neutral fill with a black outline so they stay readable on top of
  the logo. The hour hand is shorter (58 % of the half-width) and thicker than
  the minute hand (84 %).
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

## Run on own Watch (Time / Time 2)

Make sure your watch is connected to the pebble app. 
In the App go to Settings -> Connection -> Use LAN Developer Connection
Then activate Developer Connection for your Device: Devices -> Developer Connection
You need to run the ``pebble install`` command while supplying your phones ip adress.

```sh
pebble install --phone <YOUR_IP>
```

## Credits

Logo, colours and style guidance: 40C3 design team, CC0 1.0.
Fonts Jersey 10 / Hack from the styleguide package are not bundled here because
the face does not draw text.
