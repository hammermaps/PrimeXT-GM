<!-- generated from primext.fgd by scripts/fgd_docs.py, do not edit: write a page by hand instead -->

# func_rotating

Rotating Object (a brush entity).

## Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `target` | target_destination | Fire when Blocked |  |
| `speed` | integer | Rotation Speed | 0 |
| `volume` | integer | Volume (10 = loudest) | 10 |
| `fanfriction` | integer | Friction (0 - 100%) | 20 |
| `sounds` | choices | Fan Sounds: 0 = No Sound, 1 = Fast Whine, 2 = Slow Rush, 3 = Medium Rickety, 4 = Fast Beating, 5 = Slow Smooth | 0 |
| `m_iObeyTriggerMode` | choices | Trigger modes: 0 = Every trigger toggles, 1 = Obeys on and off | 0 |
| `message` | sound | WAV Name |  |
| `_minlight` | integer | _minlight |  |
| `spawnorigin` | string | X Y Z - Move here after lighting | 0 0 0 |
| `dmg` | integer | Damage inflicted when blocked | 0 |

## Spawnflags

| Flag | Meaning |
| --- | --- |
| 1 | Start ON |
| 2 | Reverse Direction |
| 4 | X Axis |
| 8 | Y Axis |
| 16 | Acc/Dcc |
| 32 | Fan Pain |
| 64 | Not Solid |
| 128 | Small Radius |
| 256 | Medium Radius |
| 512 | Large Radius |
| 1024 | Return to Start |

## Common keys

It also has the keys of [Targetname](common_keys.md#targetname), [Global](common_keys.md#global), [Parent](common_keys.md#parent), [Reflection](common_keys.md#reflection), [RenderFields](common_keys.md#renderfields), [RenderFxChoices](common_keys.md#renderfxchoices), [Angles](common_keys.md#angles), [ZHLT](common_keys.md#zhlt), [Round](common_keys.md#round).
