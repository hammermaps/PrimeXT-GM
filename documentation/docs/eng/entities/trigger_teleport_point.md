<!-- generated from primext.fgd by scripts/fgd_docs.py, do not edit: write a page by hand instead -->

# trigger_teleport_point

Teleport any entity regardless of its current location. This entity acts as a target. To teleport the player, leave Entity field empty or write: player. (a point entity).

## Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `target` | target_destination | Activate after tele |  |
| `master` | target_destination | Master |  |
| `entityname` | target_destination | Entity name |  |

## Spawnflags

| Flag | Meaning |
| --- | --- |
| 1 | Keep entity's velocity |
| 2 | Keep entity's angles |
| 4 | Remove after teleport |

## Common keys

It also has the keys of [Targetname](common_keys.md#targetname).
