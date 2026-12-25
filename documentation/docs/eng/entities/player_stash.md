<!-- generated from primext.fgd by scripts/fgd_docs.py, do not edit: write a page by hand instead -->

# player_stash

Takes things from the player, gives them back next time (a point entity).

## Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `weapons_policy` | choices | Weapons: 0 = Don't stash, 1 = Move to the stash | 1 |
| `health_policy` | choices | Health: 0 = Don't stash, 1 = Move to the stash, 2 = Copy | 0 |
| `armor_policy` | choices | Armor: 0 = Don't stash, 1 = Move to the stash, 2 = Copy | 0 |
| `light_policy` | choices | Light: 0 = Don't stash, 1 = Move to the stash, 2 = Copy | 0 |
| `longjump_policy` | choices | Long jump module: 0 = Don't stash, 1 = Move to the stash, 2 = Copy | 0 |
| `inventory_policy` | choices | Inventory: 0 = Don't stash, 1 = Move to the stash, 2 = Copy | 0 |
| `special_item_policy` | choices | Syringes: 0 = Don't stash, 1 = Move to the stash, 2 = Copy | 0 |
| `trigger_on_stash` | target_destination | Fire on take |  |
| `trigger_on_unstash` | target_destination | Fire on return |  |

## Spawnflags

| Flag | Meaning |
| --- | --- |
| 2 | No pickup icons on return |

## Common keys

It also has the keys of [Targetname](common_keys.md#targetname).
