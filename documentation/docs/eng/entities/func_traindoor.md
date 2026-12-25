<!-- generated from primext.fgd by scripts/fgd_docs.py, do not edit: write a page by hand instead -->

# func_traindoor

Special Door For BM Tram (a brush entity).

## Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `train` | target_destination | Train Name |  |
| `killtarget` | target_destination | KillTarget |  |
| `speed` | integer | Speed | 100 |
| `master` | target_destination | Master |  |
| `movesnd` | choices | Move Sound: 0 = No Sound, 1 = Servo (Sliding), 2 = Pneumatic (Sliding), 3 = Pneumatic (Rolling), 4 = Vacuum, 5 = Power Hydraulic, 6 = Large Rollers, 7 = Track Door, 8 = Snappy Metal Door, 9 = Squeaky 1, 10 = Squeaky 2 | 0 |
| `stopsnd` | choices | Stop Sound: 0 = No Sound, 1 = Clang with brake, 2 = Clang reverb, 3 = Ratchet Stop, 4 = Chunk, 5 = Light airbrake, 6 = Metal Slide Stop, 7 = Metal Lock Stop, 8 = Snappy Metal Stop | 0 |
| `wait` | integer | delay before close, -1 stay open | -1 |
| `lip` | integer | Lip | 9 |
| `target` | target_destination | Target |  |
| `delay` | integer | Delay before fire |  |
| `locked_sound` | choices | Locked Sound: 0 = None, 2 = Access Denied, 8 = Small zap, 10 = Buzz, 11 = Buzz Off, 12 = Latch Locked | 0 |

## Spawnflags

| Flag | Meaning |
| --- | --- |
| 1 | Inverse |
| 2 | Open In Moving |
| 4 | On/Off Mode |

## Common keys

It also has the keys of [Targetname](common_keys.md#targetname), [Global](common_keys.md#global), [Reflection](common_keys.md#reflection), [RenderFields](common_keys.md#renderfields), [RenderFxChoices](common_keys.md#renderfxchoices), [ZHLT](common_keys.md#zhlt), [Round](common_keys.md#round).
