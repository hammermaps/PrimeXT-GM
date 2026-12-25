<!-- generated from primext.fgd by scripts/fgd_docs.py, do not edit: write a page by hand instead -->

# game_player_settings

Equipment and values of the player. Without a name: at the start of a single player game (a point entity).

## Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `target` | target_destination | Fire afterwards |  |
| `health` | string | Health (=, +, -, &lt;, &gt; in front) |  |
| `max_health` | string | Most health |  |
| `allow_overheal` | choices | More than the most health: 0 = No, 1 = Yes | 0 |
| `armorvalue` | string | Armor (=, +, -, &lt;, &gt; in front) |  |
| `max_armor` | string | Most armor |  |
| `allow_overcharge` | choices | More than the most armor: 0 = No, 1 = Yes | 0 |
| `armor_strength` | string | Strength of the armor |  |
| `suit` | choices | Suit: -1 = Remove, 0 = No change, 1 = Give | 0 |
| `suitlogon` | choices | Suit logon: 0 = Long, 1 = Short, 2 = None | 2 |
| `suitlight` | choices | Light: -1 = Remove, 0 = No change, 1 = Flashlight, 2 = Night vision | 0 |
| `longjump` | choices | Long jump module: -1 = Remove, 0 = No change, 1 = Give | 0 |
| `antidotes` | string | Antidotes |  |
| `radcans` | string | Syringes against radiation |  |
| `adrenalines` | string | Adrenaline |  |
| `_9mm` | integer | 9mm bullets |  |
| `_357` | integer | 357 bullets |  |
| `buckshot` | integer | Shotgun shells |  |
| `ARgrenades` | integer | AR grenades |  |
| `bolts` | integer | Crossbow bolts |  |
| `rockets` | integer | Rockets |  |
| `uranium` | integer | Uranium |  |
| `Hand_Grenade` | integer | Hand grenades |  |
| `Satchel_Charge` | integer | Satchel charges |  |
| `Trip_Mine` | integer | Trip mines |  |
| `Snarks` | integer | Snarks |  |
| `weapon_crowbar` | choices | Crowbar: -1 = Remove, 0 = No change, 1 = Give, 2 = Give, also ammo of a second one | 0 |
| `weapon_9mmhandgun` | choices | Glock: -1 = Remove, 0 = No change, 1 = Give, 2 = Give, also ammo of a second one | 0 |
| `weapon_357` | choices | Python: -1 = Remove, 0 = No change, 1 = Give, 2 = Give, also ammo of a second one | 0 |
| `weapon_9mmAR` | choices | MP5: -1 = Remove, 0 = No change, 1 = Give, 2 = Give, also ammo of a second one | 0 |
| `weapon_shotgun` | choices | Shotgun: -1 = Remove, 0 = No change, 1 = Give, 2 = Give, also ammo of a second one | 0 |
| `weapon_crossbow` | choices | Crossbow: -1 = Remove, 0 = No change, 1 = Give, 2 = Give, also ammo of a second one | 0 |
| `weapon_rpg` | choices | RPG: -1 = Remove, 0 = No change, 1 = Give, 2 = Give, also ammo of a second one | 0 |
| `weapon_gauss` | choices | Tau cannon: -1 = Remove, 0 = No change, 1 = Give, 2 = Give, also ammo of a second one | 0 |
| `weapon_egon` | choices | Gluon gun: -1 = Remove, 0 = No change, 1 = Give, 2 = Give, also ammo of a second one | 0 |
| `weapon_hornetgun` | choices | Hornet gun: -1 = Remove, 0 = No change, 1 = Give, 2 = Give, also ammo of a second one | 0 |

## Common keys

It also has the keys of [Targetname](common_keys.md#targetname).
