<!-- generated from primext.fgd by scripts/fgd_docs.py, do not edit: write a page by hand instead -->

# trigger_hurt

Trigger player hurt (a brush entity).

## Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `master` | target_destination | Master |  |
| `dmg` | integer | Damage | 10 |
| `delay` | string | Delay before trigger | 0 |
| `damagetype` | choices | Damage Type: 0 = GENERIC, 1 = CRUSH, 2 = BULLET, 4 = SLASH, 8 = BURN, 16 = FREEZE, 32 = FALL, 64 = BLAST, 128 = CLUB, 256 = SHOCK, 512 = SONIC, 1024 = ENERGYBEAM, 16384 = DROWN, 32768 = PARALYSE, 65536 = NERVEGAS, 131072 = POISON, 262144 = RADIATION, 524288 = DROWNRECOVER, 1048576 = CHEMICAL, 2097152 = SLOWBURN, 4194304 = SLOWFREEZE | 0 |

## Spawnflags

| Flag | Meaning |
| --- | --- |
| 1 | Target Once |
| 2 | Start Off |
| 8 | No clients |
| 16 | FireClientOnly |
| 32 | TouchClientOnly |
| 128 | Full damage every half second |
| 256 | Ignore armor |
| 512 | No punch |

## Common keys

It also has the keys of [Targetname](common_keys.md#targetname), [Target](common_keys.md#target), [Parent](common_keys.md#parent).
