<!-- generated from primext.fgd by scripts/fgd_docs.py, do not edit: write a page by hand instead -->

# env_customize

Change entity properties (a point entity).

## Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `targetname` | target_source | Name |  |
| `target` | target_destination | Target to affect [LE] |  |
| `m_iReflection` | choices | Set Reflection: -1 = No Change, 0 = Render With Reflection, 1 = Do not Reflect, 2 = Draw Only Reflection | -1 |
| `m_iszModel` | string | Set model (e.g. models/can.mdl) |  |
| `body` | choices | Set body: -1 = (-1) No change | -1 |
| `skin` | choices | Set skin: -2 = Toggle 0/1, -1 = (-1) No change, 0 = 0 (normal), 1 = 1, 2 = 2, 3 = 3, 4 = 4, 5 = 5 | -1 |
| `m_iVisible` | choices | Visibility: 0 = No change, 1 = Visible, 2 = Invisible, 3 = Toggle, 4 = On/Off based on usetype, 5 = Off/On based on usetype | 0 |
| `m_iSolid` | choices | Solidity: 0 = No change, 1 = Solid, 2 = Not Solid, 3 = Toggle, 4 = On/Off based on usetype, 5 = Off/On based on usetype | 0 |
| `m_fFramerate` | string | Frame rate (-1 = no change) | -1 |
| `m_fController0` | choices | Bone controller 0: 0 = No change, 1024 = Set to 0 | 0 |
| `m_fController1` | choices | Bone controller 1: 0 = No change, 1024 = Set to 0 | 0 |
| `m_fController2` | choices | Bone controller 2: 0 = No change, 1024 = Set to 0 | 0 |
| `m_fController3` | choices | Bone controller 3: 0 = No change, 1024 = Set to 0 | 0 |
| `m_iClass` | choices | Set behaviour: 0 = No change, 2 = Player, 3 = Scientist, 11 = Barney, 4 = Human Military, 1 = Machine (Human Military), 5 = Alien Military, 6 = Alien Passive, 7 = Other Alien, 8 = Headcrab, 9 = Bullsquid, 99 = Barnacle, 10 = Animals (rats, roaches), 12 = Player's Bioweapon, 13 = Alien's Bioweapon, 14 = Faction A, 15 = Faction B, 16 = Faction C, 17 = Race X Predator, 18 = Race X Shock, 19 = Player Ally Military, 20 = Human Blackops, 21 = Snark, 22 = Gargantua | 0 |
| `m_bloodColor` | choices | Blood Color: 0 = No change, -1 = Don't Bleed, 247 = Red (Human), 195 = Yellow (Alien) | 0 |
| `m_voicePitch` | choices | Voice Pitch (100 = normal): -1 = (-1) No change | -1 |
| `m_iPlayerReact` | choices | Reaction to player: -1 = No Change, 0 = Normal, 1 = Ignore, 2 = Friendly until hurt, 3 = Friendly unless provoked, 4 = Enemy | -1 |
| `m_iPrisoner` | choices | Prisoner: 0 = No change, 1 = Yes, 2 = No, 3 = Toggle, 4 = On/Off based on usetype, 5 = Off/On based on usetype | 0 |
| `m_iMonsterClip` | choices | MonsterClip flag: 0 = No change, 1 = On, 2 = Off, 3 = Toggle, 4 = On/Off based on usetype, 5 = Off/On based on usetype | 0 |
| `m_iProvoked` | choices | Angry At Player: 0 = No change, 1 = Yes, 2 = No, 3 = Toggle, 4 = On/Off based on usetype, 5 = Off/On based on usetype | 0 |

## Spawnflags

| Flag | Meaning |
| --- | --- |
| 1 | Affect Corpses |
| 2 | Once Only |
| 4 | Debug Mssgs |
