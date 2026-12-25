<!-- generated from primext.fgd by scripts/fgd_docs.py, do not edit: write a page by hand instead -->

# ambient_extraspeaker

Ambient played from an own entity that follows the target (the player without one) (a point entity).

## Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `message` | sound | Sound File Path |  |
| `target` | target_destination | Entity to play from |  |
| `channel` | choices | Channel of that entity: 0 = Default (static), 1 = Weapon, 2 = Voice, 3 = Item, 4 = Body, 6 = Static | 0 |
| `health` | integer | Volume (10 = loudest) | 10 |
| `preset` | choices | Dynamic Presets: 0 = None, 1 = Huge Machine, 2 = Big Machine, 3 = Machine, 4 = Slow Fade in, 5 = Fade in, 6 = Quick Fade in, 7 = Slow Pulse, 8 = Pulse, 9 = Quick pulse, 10 = Slow Oscillator, 11 = Oscillator, 12 = Quick Oscillator, 13 = Grunge pitch, 14 = Very low pitch, 15 = Low pitch, 16 = High pitch, 17 = Very high pitch, 18 = Screaming pitch, 19 = Oscillate spinup/down, 20 = Pulse spinup/down, 21 = Random pitch, 22 = Random pitch fast, 23 = Incremental Spinup, 24 = Alien, 25 = Bizzare, 26 = Planet X, 27 = Haunted | 0 |
| `volstart` | integer | Start Volume | 0 |
| `fadein` | integer | Fade in time (0-100) | 0 |
| `fadeout` | integer | Fade out time (0-100) | 0 |
| `pitch` | integer | Pitch (&gt; 100 = higher) | 100 |
| `pitchstart` | integer | Start Pitch | 100 |
| `spinup` | integer | Spin up time (0-100) | 0 |
| `spindown` | integer | Spin down time (0-100) | 0 |
| `lfotype` | integer | LFO type 0)off 1)sqr 2)tri 3)rnd | 0 |
| `lforate` | integer | LFO rate (0-1000) | 0 |
| `lfomodpitch` | integer | LFO mod pitch (0-100) | 0 |
| `lfomodvol` | integer | LFO mod vol (0-100) | 0 |
| `cspinup` | integer | Incremental spinup count | 0 |

## Spawnflags

| Flag | Meaning |
| --- | --- |
| 1 | Play Everywhere |
| 2 | Small Radius |
| 4 | Medium Radius |
| 8 | Large Radius |
| 16 | Start Silent |
| 32 | Not Toggled |

## Common keys

It also has the keys of [Targetname](common_keys.md#targetname), [Parent](common_keys.md#parent).
