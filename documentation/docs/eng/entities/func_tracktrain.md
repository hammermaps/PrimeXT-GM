<!-- generated from primext.fgd by scripts/fgd_docs.py, do not edit: write a page by hand instead -->

# func_tracktrain

Track Train (a brush entity).

## Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `target` | target_destination | First stop target |  |
| `master` | target_destination | Master |  |
| `sounds` | choices | Sound: 0 = None, 1 = Rail 1, 2 = Rail 2, 3 = Rail 3, 4 = Rail 4, 5 = Rail 6, 6 = Rail 7 | 0 |
| `soundstart` | sound | Custom Start Sound |  |
| `soundstop` | sound | Custom Stop Sound |  |
| `wheels` | integer | Distance between the wheels | 50 |
| `height` | integer | Height above track | 4 |
| `startspeed` | integer | Initial speed | 0 |
| `speed` | integer | Speed (units per second) | 64 |
| `dmg` | integer | Damage on crush | 0 |
| `volume` | integer | Volume (10 = loudest) | 10 |
| `bank` | string | Bank angle on turns | 0 |
| `_minlight` | string | Minimum light level |  |
| `touch_proxy_name` | string | Name of a point that follows the train |  |

## Spawnflags

| Flag | Meaning |
| --- | --- |
| 1 | No Pitch (X-rot) |
| 2 | No User Control |
| 8 | Passable |
| 16 | No Fire on Pass |

## Common keys

It also has the keys of [Targetname](common_keys.md#targetname), [Global](common_keys.md#global), [Reflection](common_keys.md#reflection), [RenderFields](common_keys.md#renderfields), [RenderFxChoices](common_keys.md#renderfxchoices), [ZHLT](common_keys.md#zhlt), [Round](common_keys.md#round), [SoundRadius](common_keys.md#soundradius), [MoverBlocking](common_keys.md#moverblocking).
