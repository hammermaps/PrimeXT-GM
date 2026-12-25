<!-- generated from primext.fgd by scripts/fgd_docs.py, do not edit: write a page by hand instead -->

# light_shadow

Dynamic shadow control (a point entity).

## Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `targetname` | target_source | Name |  |
| `target` | target_destination | Target solid entity |  |
| `style` | choices | Appearance (no name allowed):  = Normal, 10 = Fluorescent flicker, 2 = Slow, strong pulse, 11 = Slow pulse, noblack, 5 = Gentle pulse, 1 = Flicker A, 6 = Flicker B, 3 = Candle A, 7 = Candle B, 8 = Candle C, 4 = Fast strobe, 9 = Slow strobe, 12 = Underwater mutation |  |
| `pattern` | string | Custom Appearance |  |
| `convertto` | choices | Classname in game: light = light, light_spot = light_spot | light |

## Spawnflags

| Flag | Meaning |
| --- | --- |
| 1 | Initially dark |
| 2048 | Not in Deathmatch |
