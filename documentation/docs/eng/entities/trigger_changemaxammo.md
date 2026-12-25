<!-- generated from primext.fgd by scripts/fgd_docs.py, do not edit: write a page by hand instead -->

# trigger_changemaxammo

Changes how much ammo the player can carry (a point entity).

## Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `message` | choices | Ammo: 9mm = 9mm bullets, buckshot = Shotgun shells, 357 = 357 bullets, ARgrenades = AR grenades, bolts = Crossbow bolts, rockets = Rockets, uranium = Uranium, Hand Grenade = Hand grenades, Satchel Charge = Satchel charges, Trip Mine = Trip mines, Snarks = Snarks, Hornets = Hornets, spores = Spores | 9mm |
| `m_iMaxAmmo` | integer | Amount | 100 |
| `m_Mode` | choices | Mode: 0 = Set, 1 = Default, 2 = Add, 3 = Subtract | 0 |

## Spawnflags

| Flag | Meaning |
| --- | --- |
| 1 | All players |
| 2 | Remove the rest |

## Common keys

It also has the keys of [Targetname](common_keys.md#targetname), [Targetx](common_keys.md#targetx), [Target](common_keys.md#target).
