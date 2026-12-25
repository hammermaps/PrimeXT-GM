<!-- generated from primext.fgd by scripts/fgd_docs.py, do not edit: write a page by hand instead -->

# momentary_door

Momentary/Continuous door (a brush entity).

## Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `master` | target_destination | Master |  |
| `speed` | integer | Speed | 100 |
| `movesnd` | choices | Move Sound: 0 = No Sound, 1 = Servo (Sliding), 2 = Pneumatic (Sliding), 3 = Pneumatic (Rolling), 4 = Vacuum, 5 = Power Hydraulic, 6 = Large Rollers, 7 = Track Door, 8 = Snappy Metal Door, 9 = Squeaky 1, 10 = Squeaky 2 | 0 |
| `stopsnd` | choices | Stop Sound: 0 = No Sound, 1 = Clang with brake, 2 = Clang reverb, 3 = Ratchet Stop, 4 = Chunk, 5 = Light airbrake, 6 = Metal Slide Stop, 7 = Metal Lock Stop, 8 = Snappy Metal Stop | 0 |
| `lip` | integer | Lip |  |
| `dmg` | integer | Damage inflicted when blocked | 0 |

## Spawnflags

| Flag | Meaning |
| --- | --- |
| 1 | Starts Open |
| 2 | Constant Speed |
| 4 | On/Off Mode |
| 8 | Passable |

## Common keys

It also has the keys of [Targetname](common_keys.md#targetname), [Target](common_keys.md#target), [Targetx](common_keys.md#targetx), [Parent](common_keys.md#parent), [Angles](common_keys.md#angles), [RenderFields](common_keys.md#renderfields), [RenderFxChoices](common_keys.md#renderfxchoices), [ZHLT](common_keys.md#zhlt), [Round](common_keys.md#round), [Appearflags](common_keys.md#appearflags), [MoverEvents](common_keys.md#moverevents), [OpenEvents](common_keys.md#openevents), [SoundRadius](common_keys.md#soundradius), [MoverBlocking](common_keys.md#moverblocking).
