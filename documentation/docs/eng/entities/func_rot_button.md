<!-- generated from primext.fgd by scripts/fgd_docs.py, do not edit: write a page by hand instead -->

# func_rot_button

RotatingButton (a brush entity).

## Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `target` | target_destination | Targetted object |  |
| `changetarget` | target_destination | ChangeTarget Name |  |
| `master` | target_destination | Master |  |
| `speed` | integer | Speed | 50 |
| `health` | integer | Health (shootable if &gt; 0) |  |
| `sounds` | choices | Sounds: 21 = Squeaky, 22 = Squeaky Pneumatic, 23 = Ratchet Groan, 24 = Clean Ratchet, 25 = Gas Clunk | 21 |
| `wait` | choices | Delay before reset: -1 = Stays pressed | 3 |
| `delay` | string | Delay before trigger | 0 |
| `distance` | integer | Distance (deg) | 90 |
| `_minlight` | integer | _minlight |  |

## Spawnflags

| Flag | Meaning |
| --- | --- |
| 1 | Not solid |
| 2 | Reverse Dir |
| 32 | Toggle |
| 64 | X Axis |
| 128 | Y Axis |
| 256 | Touch Activates |

## Common keys

It also has the keys of [Targetname](common_keys.md#targetname), [Global](common_keys.md#global), [Parent](common_keys.md#parent), [Reflection](common_keys.md#reflection), [RenderFields](common_keys.md#renderfields), [RenderFxChoices](common_keys.md#renderfxchoices), [Angles](common_keys.md#angles), [ZHLT](common_keys.md#zhlt), [Round](common_keys.md#round), [ButtonExtra](common_keys.md#buttonextra), [LockSounds](common_keys.md#locksounds), [PlayerUse](common_keys.md#playeruse).
