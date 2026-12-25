<!-- generated from primext.fgd by scripts/fgd_docs.py, do not edit: write a page by hand instead -->

# player_inventory

Changes the inventory of the player (a point entity).

## Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `item_name` | string | Inventory item (empty = all, remove only) |  |
| `operation` | choices | Operation: -1 = Remove, 0 = Like the trigger type, 1 = Add, 2 = Set | 1 |
| `count` | integer | Count | 1 |
| `on_count_change` | target_destination | Fire if the count changed |  |
| `on_max_count_limit` | target_destination | Fire if the player has the most already |  |
| `on_count_overflow` | target_destination | Fire if not all of them fit |  |
| `on_item_limit` | target_destination | Fire if there is no room for a new kind |  |

## Spawnflags

| Flag | Meaning |
| --- | --- |
| 1 | Remove on fire |
| 2 | Ignore the most |

## Common keys

It also has the keys of [Targetname](common_keys.md#targetname).
