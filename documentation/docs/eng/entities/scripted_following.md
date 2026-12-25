<!-- generated from primext.fgd by scripts/fgd_docs.py, do not edit: write a page by hand instead -->

# scripted_following

Lets an ally follow the player or stay (a point entity).

## Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `entity` | string | Affected monster |  |
| `use_type` | choices | Action: -1 = Stop following, 0 = Depends on the input (on, off, toggle), 1 = Start following | 1 |
| `on_start_following` | target_destination | Fire when it begins to follow |  |
| `on_stop_following` | target_destination | Fire when it stops |  |

## Spawnflags

| Flag | Meaning |
| --- | --- |
| 1 | Remove on fire |

## Common keys

It also has the keys of [Targetname](common_keys.md#targetname).
