<!-- generated from primext.fgd by scripts/fgd_docs.py, do not edit: write a page by hand instead -->

# worldspawn

World entity (a brush entity).

## Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `message` | string | Map Description / Title |  |
| `freeroam` | choices | Monsters wander between the nodes: 0 = No, 1 = Yes | 0 |
| `_format` | choices | Map format:  = Default (BSP30), bsp30 = BSP30, pxwm = PXWM (large worlds, many switchable lights) |  |
| `skyname` | string | Environment map (cl_skyname) |  |
| `sounds` | integer | CD track to play | 1 |
| `light` | integer | Default light level |  |
| `WaveHeight` | string | Default wave height | 0.0 |
| `MaxRange` | string | Max viewable distance | 131072 |
| `chaptertitle` | string | Chapter Title Message |  |
| `time` | string | Day time (hours minutes) | -1 -1 |
| `startdark` | choices | Level Fade In: 0 = No, 1 = Yes | 0 |
| `gametitle` | choices | Display game title: 0 = No, 1 = Yes | 0 |
| `newunit` | choices | New Level Unit: 0 = No, keep current, 1 = Yes, clear previous levels | 0 |
| `mapteams` | string | Map Team List |  |
| `defaultteam` | choices | Default Team: 0 = Fewest Players, 1 = First Team | 0 |
| `gravity` | string | Global Gravity (0..800) | 800 |
| `fog` | color255 | Global Fog (R G B D) | 0 0 0 0 |
| `fog_start` | string | Fog starts at this distance | 0 |
| `fog_height` | string | Fog height on the sky (0 = covers all of it) | 0 |
| `sky_sun` | string | Sun disc and light shafts drawn over the sky, 0 to 1. Use 0 if the sky picture already has a sun | 1 |
