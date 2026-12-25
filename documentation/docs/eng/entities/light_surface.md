<!-- generated from primext.fgd by scripts/fgd_docs.py, do not edit: write a page by hand instead -->

# light_surface

Advanced texture light (a point entity).

## Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `_tex` | string | Texture name |  |
| `_frange` | string | Filter max distance |  |
| `_fdist` | string | Filter max dist to plane |  |
| `_fclass` | string | Filter entity classname |  |
| `_fname` | string | Filter entity name |  |
| `_light` | string | Texture brightness | 80 |
| `_cone` | string | Inner(bright) angle(90default) |  |
| `_cone2` | string | Outer(fading) angle(90default) |  |
| `_scale` | string | Adjust emit scale(1.0default) |  |
| `_chop` | string | Grid size of sampling |  |
| `_fast` | choices | Fast:  = Auto, 1 = Yes, 2 = No |  |
| `convertto` | choices | Classname in game: light = light, light_spot = light_spot | light |
| `targetname` | target_source | Name |  |
| `style` | choices | Appearance (no name allowed):  = Normal, 10 = Fluorescent flicker, 2 = Slow, strong pulse, 11 = Slow pulse, noblack, 5 = Gentle pulse, 1 = Flicker A, 6 = Flicker B, 3 = Candle A, 7 = Candle B, 8 = Candle C, 4 = Fast strobe, 9 = Slow strobe, 12 = Underwater mutation |  |
| `pattern` | string | Custom Appearance |  |

## Spawnflags

| Flag | Meaning |
| --- | --- |
| 1 | Initially dark |
| 2048 | Not in Deathmatch |
