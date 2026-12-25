<!-- generated from primext.fgd by scripts/fgd_docs.py, do not edit: write a page by hand instead -->

# func_train

Moving platform (a brush entity).

## Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `target` | target_destination | First Stop Target |  |
| `netname` | target_destination | Fire when Crossing path_corner |  |
| `movesnd` | choices | Move Sound: 0 = No Sound, 1 = big elev 1, 2 = big elev 2, 3 = tech elev 1, 4 = tech elev 2, 5 = tech elev 3, 6 = freight elev 1, 7 = freight elev 2, 8 = heavy elev, 9 = rack elev, 10 = rail elev, 11 = squeek elev, 12 = odd elev 1, 13 = odd elev 2 | 0 |
| `stopsnd` | choices | Stop Sound: 0 = No Sound, 1 = big elev stop1, 2 = big elev stop2, 3 = freight elev stop, 4 = heavy elev stop, 5 = rack stop, 6 = rail stop, 7 = squeek stop, 8 = quick stop | 0 |
| `skin` | choices | Contents (if not solid):  = default, -1 = if non solid Empty, -3 = if non solid swimable water, -7 = if non solid Volumetric Light |  |
| `speed` | integer | Speed (units per second) | 64 |
| `avelocity` | string | Angular Veocity (y z x) |  |
| `dmg` | integer | Damage on crush | 0 |
| `volume` | string | Sound Volume 0.0 - 1.0 | 0.85 |
| `_minlight` | string | Minimum light level |  |

## Spawnflags

| Flag | Meaning |
| --- | --- |
| 2 | Align by Origin |
| 8 | Not solid |
| 4 | Initially on |
| 64 | No default damage |

## Common keys

It also has the keys of [Targetname](common_keys.md#targetname), [Global](common_keys.md#global), [Reflection](common_keys.md#reflection), [RenderFields](common_keys.md#renderfields), [RenderFxChoices](common_keys.md#renderfxchoices), [ZHLT](common_keys.md#zhlt), [Round](common_keys.md#round), [MoverEvents](common_keys.md#moverevents), [SoundRadius](common_keys.md#soundradius), [MoverBlocking](common_keys.md#moverblocking).
