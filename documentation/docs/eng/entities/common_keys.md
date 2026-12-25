<!-- generated from primext.fgd by scripts/fgd_docs.py, do not edit: write a page by hand instead -->

# Common keys

Keys that many entities share, by the FGD base class.

## Ammo

Includes [Appearflags](#appearflags).

## Angles

### Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `angles` | string | Pitch Yaw Roll (Y Z X) | 0 0 0 |

## Appearflags

### Spawnflags

| Flag | Meaning |
| --- | --- |
| 2048 | Not in Deathmatch |

## BaseTank

### Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `master` | target_destination | (Team) Master |  |
| `firemaster` | target_destination | Fire Master |  |
| `extra_barrels` | target_destination | Extra barrels. Other tanks that turn and fire with this one |  |
| `m_iszLocusFire` | target_destination | Trigger when firing [barrel = locus]. *locus is the end of the barrel and its direction |  |
| `bulletCount` | integer | Bullet count (0 = unlimited) | 0 |
| `player_weapon_volume` | integer | Loudness for monsters. When a player fires. 0 is the usual, -1 is silent | 0 |
| `firetarget` | string | Fire Target (classname or targetname) |  |
| `yawrate` | string | Yaw rate | 30 |
| `yawrange` | string | Yaw range | 180 |
| `yawtolerance` | string | Yaw tolerance | 15 |
| `pitchrate` | string | Pitch rate | 0 |
| `pitchrange` | string | Pitch range | 0 |
| `pitchtolerance` | string | Pitch tolerance | 5 |
| `barrel` | string | Barrel Length | 0 |
| `barrely` | string | Barrel Horizontal | 0 |
| `barrelz` | string | Barrel Vertical | 0 |
| `spritesmoke` | string | Smoke Sprite |  |
| `smokerendermode` | choices | Render mode of the smoke: 0 = Default (texture), 3 = Glow, 4 = Solid, 5 = Additive | 0 |
| `spriteflash` | string | Flash Sprite |  |
| `spritescale` | string | Sprite scale | 1 |
| `rotatesound` | sound | Rotate Sound |  |
| `firerate` | string | Rate of Fire | 1 |
| `bullet_damage` | string | Damage Per Bullet | 0 |
| `persistence` | string | Firing persistence | 1 |
| `firespread` | choices | Bullet accuracy: 0 = Perfect Shot, 1 = Small cone, 2 = Medium cone, 3 = Large cone, 4 = Extra-large cone | 0 |
| `minRange` | string | Minmum target range | 0 |
| `maxRange` | string | Maximum target range | 0 |
| `_minlight` | string | Minimum light level |  |
| `m_iClass` | choices | Set behaviour: 0 = No change, 2 = Player, 3 = Scientist, 11 = Barney, 4 = Human Military, 1 = Machine (Human Military), 5 = Alien Military, 6 = Alien Passive, 7 = Other Alien, 8 = Headcrab, 9 = Bullsquid, 99 = Barnacle, 10 = Animals (rats, roaches), 12 = Player's Bioweapon, 13 = Alien's Bioweapon, 14 = Faction A, 15 = Faction B, 16 = Faction C, 17 = Race X Predator, 18 = Race X Shock, 19 = Player Ally Military, 20 = Human Blackops, 21 = Snark, 22 = Gargantua | 0 |
| `m_iPlayerReact` | choices | Reaction to player: -1 = No Change, 0 = Normal, 1 = Ignore, 2 = Friendly until hurt, 3 = Friendly unless provoked, 4 = Enemy | -1 |

### Spawnflags

| Flag | Meaning |
| --- | --- |
| 1 | Active |
| 16 | Only Direct Vis |
| 32 | Controllable |
| 64 | Laser Spot |
| 128 | Match Crosshair |
| 256 | Smoke when empty |
| 512 | Smoke at origin |

Includes [Targetname](#targetname), [Target](#target), [Parent](#parent), [Reflection](#reflection), [RenderFields](#renderfields), [Global](#global), [Angles](#angles).

## BeamStartEnd

### Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `LightningStart` | target_destination | Start Entity |  |
| `LightningEnd` | target_destination | Ending Entity |  |

## Breakable

### Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `target` | target_destination | Target on break |  |
| `health` | integer | Strength | 1 |
| `material` | choices | Material type: 0 = Glass, 1 = Wood, 2 = Metal, 3 = Flesh, 4 = Cinder Block, 5 = Ceiling Tile, 6 = Computer, 7 = Unbreakable Glass, 8 = Rocks | 0 |
| `explosion` | choices | Gibs Direction: 0 = Random, 1 = Relative to Attack | 0 |
| `delay` | string | Delay before fire | 0 |
| `gibmodel` | studio | Gib Model |  |
| `spawnobject` | choices | Spawn On Break: 0 = Nothing, 1 = Battery, 2 = Healthkit, 3 = 9mm Handgun, 4 = 9mm Clip, 5 = Machine Gun, 6 = Machine Gun Clip, 7 = Machine Gun Grenades, 8 = Shotgun, 9 = Shotgun Shells, 10 = Crossbow, 11 = Crossbow Bolts, 12 = 357, 13 = 357 clip, 14 = RPG, 15 = RPG Clip, 16 = Gauss clip, 17 = Hand grenade, 18 = Tripmine, 19 = Satchel Charge, 20 = Snark, 21 = Hornet Gun, 22 = Crowbar, 23 = Pipe wrench, 24 = Sniper rifle, 25 = Sniper rifle clip, 26 = Knife, 27 = M249, 28 = Penguins, 29 = M249 clip, 30 = Spore launcher, 31 = Displacer, 32 = 9mm box, 35 = Desert Eagle, 36 = Barnacle grapple, 38 = HEV suit | 0 |
| `explodemagnitude` | integer | Explode Magnitude (0=none) | 0 |
| `spawnobject_name` | string | Spawn On Break (classname). Replaces the list above |  |
| `m_iGibs` | integer | Number of gibs. 0 depends on the size, -1 is none | 0 |
| `gibscale` | string | Gib scale | 1 |
| `whenhit` | target_destination | Target when hit. The activator is at the place of the hit, its velocity is the direction |  |
| `target_activator` | choices | Activator of the target: 0 = Nobody, 1 = This breakable, 2 = Attacker or activator | 0 |
| `damagetype` | choices | Accepted damage: 0 = Everything, 2 = Bullets, 132 = Melee, 2097160 = Fire, 4194320 = Cold, 64 = Explosion, 256 = Electricity, 512 = Sound, 1024 = Energy beam, 1048576 = Acid | 0 |
| `switch_texture_when_damaged` | choices | Alternate texture when damaged: 0 = No, 1 = With half of the strength or less | 0 |
| `spark_when_hit` | choices | Sparks when hit: 0 = Only computers, 1 = Yes | 0 |

Includes [Targetname](#targetname), [Global](#global).

## BrushRecharger

### Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `CustomStartSound` | sound | Custom Start Sound |  |
| `CustomLoopSound` | sound | Custom Loop Sound |  |
| `CustomDeniedSound` | sound | Custom Denied Sound |  |
| `CustomRechargeSound` | sound | Custom Recharge Sound |  |
| `dmdelay` | integer | Deathmatch Recharge Delay | 0 |
| `_minlight` | string | Minimum light level |  |

### Spawnflags

| Flag | Meaning |
| --- | --- |
| 1 | Starts empty |
| 16 | Direct use only |

Includes [Recharger](#recharger).

## ButtonExtra

### Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `noise` | sound | Sound file. Instead of the number |  |
| `usetype` | choices | Trigger type: -1 = Off, 0 = Toggle, 1 = On, 2 = On, off on the way back (toggle), 3 = Off, on on the way back (toggle) | 0 |
| `trigger_before_move` | target_destination | Target before it moves |  |
| `trigger_on_return` | target_destination | Target after it came back |  |
| `target_on_locked` | target_destination | Target if locked. At most every 2 seconds |  |
| `wait_toggle` | string | Pause of toggle buttons. Seconds until it can be used again | 0 |

Includes [LockSounds](#locksounds), [PlayerUse](#playeruse).

## DeadMonster

### Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `model` | studio | Custom model |  |
| `health` | string | Health. 8 if it is empty, large aliens have half of their usual health |  |
| `bloodcolor` | choices | Blood: 0 = Usual, -1 = None, 1 = Red, 2 = Yellow | 0 |
| `gibmodel` | studio | Gib model |  |
| `TriggerTarget` | target_destination | TriggerTarget |  |
| `TriggerCondition` | choices | Trigger Condition: 0 = No Trigger, 4 = Corpse is gibbed | 0 |

### Spawnflags

| Flag | Meaning |
| --- | --- |
| 2 | Don't drop to the floor |
| 4 | Not solid |

Includes [Reflection](#reflection), [Targetname](#targetname), [Appearflags](#appearflags), [RenderFields](#renderfields), [Angles](#angles).

## DeadTurret

### Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `model` | studio | Custom model |  |
| `sequence` | choices | Animation Sequence (editor): 5 = die | 5 |

Includes [Reflection](#reflection), [Targetname](#targetname), [Appearflags](#appearflags), [RenderFields](#renderfields), [Angles](#angles).

## Door

### Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `chaintarget` | target_destination | Door To Link With (depr.) |  |
| `killtarget` | target_destination | KillTarget |  |
| `speed` | integer | Speed | 100 |
| `master` | target_destination | Master |  |
| `movesnd` | choices | Move Sound: 0 = No Sound, 1 = Servo (Sliding), 2 = Pneumatic (Sliding), 3 = Pneumatic (Rolling), 4 = Vacuum, 5 = Power Hydraulic, 6 = Large Rollers, 7 = Track Door, 8 = Snappy Metal Door, 9 = Squeaky 1, 10 = Squeaky 2 | 0 |
| `stopsnd` | choices | Stop Sound: 0 = No Sound, 1 = Clang with brake, 2 = Clang reverb, 3 = Ratchet Stop, 4 = Chunk, 5 = Light airbrake, 6 = Metal Slide Stop, 7 = Metal Lock Stop, 8 = Snappy Metal Stop | 0 |
| `wait` | integer | delay before close, -1 stay open | 4 |
| `lip` | integer | Lip |  |
| `dmg` | integer | Damage inflicted when blocked | 0 |
| `message` | target_destination | Fire on Fully Opened |  |
| `target` | target_destination | Target |  |
| `delay` | string | Delay before fire |  |
| `netname` | target_destination | Fire on Close |  |
| `health` | integer | Health (shoot open) | 0 |
| `locked_sound` | choices | Locked Sound: 0 = None, 2 = Access Denied, 8 = Small zap, 10 = Buzz, 11 = Buzz Off, 12 = Latch Locked | 0 |
| `unlocked_sound` | choices | Unlocked Sound: 0 = None, 1 = Big zap &amp; Warmup, 3 = Access Granted, 4 = Quick Combolock, 5 = Power Deadbolt 1, 6 = Power Deadbolt 2, 7 = Plunger, 8 = Small zap, 9 = Keycard Sound, 10 = Buzz, 13 = Latch Unlocked | 0 |
| `locked_sentence` | choices | Locked Sentence: 0 = None, 1 = Gen. Access Denied, 2 = Security Lockout, 3 = Blast Door, 4 = Fire Door, 5 = Chemical Door, 6 = Radiation Door, 7 = Gen. Containment, 8 = Maintenance Door, 9 = Broken Shut Door | 0 |
| `unlocked_sentence` | choices | Unlocked Sentence: 0 = None, 1 = Gen. Access Granted, 2 = Security Disengaged, 3 = Blast Door, 4 = Fire Door, 5 = Chemical Door, 6 = Radiation Door, 7 = Gen. Containment, 8 = Maintenance area | 0 |
| `_minlight` | string | Minimum light level |  |

### Spawnflags

| Flag | Meaning |
| --- | --- |
| 1 | Starts Open |
| 4 | On/Off Mode |
| 8 | Passable |
| 32 | Toggle |
| 256 | Use Only |
| 512 | Monsters Can't |
| 1024 | Opens by touch with a name or 'Use Only' |

Includes [Appearflags](#appearflags), [Targetname](#targetname), [Reflection](#reflection), [RenderFields](#renderfields), [Global](#global), [Angles](#angles), [DoorExtra](#doorextra).

## DoorExtra

### Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `return_speed` | integer | Speed of the way back. 0 is the normal speed | 0 |
| `returnstopsnd` | choices | Stop sound of the way back: 0 = Same as stop sound, 1 = Clang with brake, 2 = Clang reverb, 3 = Ratchet Stop, 4 = Chunk, 5 = Light airbrake, 6 = Metal Slide Stop, 7 = Metal Lock Stop, 8 = Snappy Metal Stop, 255 = No Sound | 0 |
| `noise1` | sound | Move sound file. Instead of the number |  |
| `noise2` | sound | Stop sound file. Instead of the number |  |
| `noise3` | sound | File of the stop sound of the way back. Instead of the number |  |
| `m_iObeyTriggerMode` | choices | On and off open and close: 0 = No, always toggle, 1 = Yes, at the end positions, 2 = Yes, also turns around while it moves | 0 |
| `m_fIgnoreTargetname` | choices | Opens by touch with a name: 0 = No, 1 = Yes | 0 |
| `blocker_recheck` | choices | Go on after the blocker died: 0 = As set for the game, 1 = Yes, 2 = No | 0 |

Includes [MoverEvents](#moverevents), [OpenEvents](#openevents), [SoundRadius](#soundradius), [MoverBlocking](#moverblocking), [LockSounds](#locksounds), [PlayerUse](#playeruse).

## Filter

### Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `netname` | string | Filter (classname or targetname) |  |

## Fire

### Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `netname` | target_destination | Fire When turnOFF |  |
| `message` | target_destination | Fire When turnON |  |

## gibshooterbase

### Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `m_iGibs` | integer | Number of Gibs | 3 |
| `delay` | string | Delay between shots. -1 shoots all at once | 0.1 |
| `m_flVelocity` | string | Gib Velocity. A number or an entity with a number. A factor if a direction is set | 200 |
| `m_iszPosition` | string | Shoot from. Position, this entity if empty |  |
| `m_iszVelocity` | string | Shoot to. Direction or velocity, the angles of this entity if empty |  |
| `m_flVariance` | string | Course Variance | 0.15 |
| `m_flGibLife` | string | Gib Life | 4 |

### Spawnflags

| Flag | Meaning |
| --- | --- |
| 1 | Repeatable |
| 4 | Fade in the air |
| 8 | Start at once |

Includes [Targetname](#targetname), [Angles](#angles), [Parent](#parent).

## Global

### Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `globalname` | string | Global Entity Name |  |

## ItemRecharger

### Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `ent_template` | string | Template (templates/entities.json) |  |
| `model` | studio | Alternative Model |  |
| `collision_type` | choices | Collision: 0 = Narrow box, the arm turns smoothly, 1 = Box of the model, the arm turns in steps | 0 |

Includes [Recharger](#recharger), [Angles](#angles), [Reflection](#reflection).

## Light

### Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `firetarget` | target_destination | Fire with light's state |  |
| `_light` | color255 | Brightness | 255 255 128 200 |
| `style` | Choices | Appearance: 0 = Normal, 10 = Fluorescent flicker, 2 = Slow, strong pulse, 11 = Slow pulse, noblack, 5 = Gentle pulse, 1 = Flicker A, 6 = Flicker B, 3 = Candle A, 7 = Candle B, 8 = Candle C, 4 = Fast strobe, 9 = Slow strobe, 12 = Underwater | 0 |
| `pattern` | string | Custom Appearance |  |
| `m_iTurnOnStyle` | Choices | TurnOnStyle: 0 = Normal, 10 = Fluorescent flicker, 2 = Slow, strong pulse, 11 = Slow pulse, noblack, 5 = Gentle pulse, 1 = Flicker A, 6 = Flicker B, 3 = Candle A, 7 = Candle B, 8 = Candle C, 4 = Fast strobe, 9 = Slow strobe, 12 = Underwater | 0 |
| `m_iTurnOnTime` | integer | TurnOffTime |  |
| `m_iTurnOffStyle` | Choices | TurnOffStyle: 0 = Normal, 10 = Fluorescent flicker, 2 = Slow, strong pulse, 11 = Slow pulse, noblack, 5 = Gentle pulse, 1 = Flicker A, 6 = Flicker B, 3 = Candle A, 7 = Candle B, 8 = Candle C, 4 = Fast strobe, 9 = Slow strobe, 12 = Underwater | 0 |
| `m_iTurnOffTime` | integer | TurnOffTime |  |
| `m_iOnStyle` | Choices | OnStyle: 0 = Normal, 10 = Fluorescent flicker, 2 = Slow, strong pulse, 11 = Slow pulse, noblack, 5 = Gentle pulse, 1 = Flicker A, 6 = Flicker B, 3 = Candle A, 7 = Candle B, 8 = Candle C, 4 = Fast strobe, 9 = Slow strobe, 12 = Underwater | 0 |
| `m_iOffStyle` | Choices | OffStyle: 0 = Normal, 10 = Fluorescent flicker, 2 = Slow, strong pulse, 11 = Slow pulse, noblack, 5 = Gentle pulse, 1 = Flicker A, 6 = Flicker B, 3 = Candle A, 7 = Candle B, 8 = Candle C, 4 = Fast strobe, 9 = Slow strobe, 12 = Underwater | 0 |

## LockSounds

### Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `locked_sound_override` | sound | Locked sound file. Instead of the number |  |
| `unlocked_sound_override` | sound | Unlocked sound file. Instead of the number |  |
| `locked_sentence_override` | string | Locked sentence group. Name of a group in sentences.txt |  |
| `unlocked_sentence_override` | string | Unlocked sentence group. Name of a group in sentences.txt |  |

## Monster

### Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `freeroam` | choices | Wandering between nodes: 0 = As the map says, 1 = Never, 2 = Always | 0 |
| `health` | integer | Initial Health (0 = normal) |  |
| `model` | studio | Custom Model |  |
| `skin` | integer | Skin |  |
| `body` | integer | Body |  |
| `m_iClass` | choices | Behave as: 0 = No change, 2 = Player, 3 = Scientist, 11 = Barney, 4 = Human Military, 1 = Machine (Human Military), 5 = Alien Military, 6 = Alien Passive, 7 = Other Alien, 8 = Headcrab, 9 = Bullsquid, 99 = Barnacle, 10 = Animals (rats, roaches), 12 = Player's Bioweapon, 13 = Alien's Bioweapon, 14 = Faction A, 15 = Faction B, 16 = Faction C, 17 = Race X Predator, 18 = Race X Shock, 19 = Player Ally Military, 20 = Human Blackops, 21 = Snark, 22 = Gargantua | 0 |
| `TriggerTarget` | String | TriggerTarget |  |
| `TriggerCondition` | Choices | Trigger Condition: 0 = No Trigger, 1 = See Player, Mad at Player, 2 = Take Damage, 3 = 50% Health Remaining, 4 = Death, 7 = Hear World, 8 = Hear Player, 9 = Hear Combat, 10 = See Player Unconditional, 11 = See Player, Not In Combat | 0 |
| `TriggerAltCondition` | Choices | Second Trigger Condition: 0 = No Trigger, 1 = See Player, Mad at Player, 2 = Take Damage, 3 = 50% Health Remaining, 4 = Death, 7 = Hear World, 8 = Hear Player, 9 = Hear Combat, 10 = See Player Unconditional, 11 = See Player, Not In Combat | 0 |
| `trigger_on_death` | target_destination | Fire on death. In addition to the trigger target |  |
| `is_player_ally` | choices | Is player ally. Enemies become allies of the player, allies become enemies: 0 = No, 1 = Yes | 0 |
| `prisonerto` | choices | Prisoner to. Neither side attacks the other: 0 = Nobody, 3 = Scientist, 11 = Barney, 4 = Human Military, 1 = Machine, 5 = Alien Military, 6 = Alien Passive, 7 = Other Alien, 8 = Headcrab, 9 = Bullsquid, 14 = Faction A, 15 = Faction B, 16 = Faction C, 17 = Race X Predator, 18 = Race X Shock, 19 = Player Ally Military, 20 = Human Blackops | 0 |
| `ignoredby` | choices | Ignored by. Only this class doesn't attack: 0 = Nobody, 3 = Scientist, 11 = Barney, 4 = Human Military, 1 = Machine, 5 = Alien Military, 6 = Alien Passive, 7 = Other Alien, 8 = Headcrab, 9 = Bullsquid, 14 = Faction A, 15 = Faction B, 16 = Faction C, 17 = Race X Predator, 18 = Race X Shock, 19 = Player Ally Military, 20 = Human Blackops | 0 |
| `bloodcolor` | choices | Blood color: 0 = Default, -1 = No blood, 1 = Red, 2 = Yellow | 0 |
| `gibmodel` | studio | Gib model |  |
| `gib_policy` | choices | Gibs: 0 = Depends on the damage, 1 = Preferred, 2 = Avoided | 0 |
| `field_of_view` | string | Field of view. Cosine of half the angle: 0.5 sees 120 degrees, -1 everything, 0 is the usual value |  |
| `soundmask` | integer | Heard sounds. 0 usual, -1 none, otherwise the sum of 1 combat, 2 world, 4 player, 8 carcass, 16 meat, 32 danger, 64 garbage. With 1024 these are removed from the usual ones | 0 |
| `minhullsize` | string | Size, smallest corner. -16 -16 0, empty is the usual size |  |
| `maxhullsize` | string | Size, biggest corner |  |

### Spawnflags

| Flag | Meaning |
| --- | --- |
| 1 | WaitTillSeen |
| 2 | Gag |
| 4 | MonsterClip |
| 16 | Prisoner |
| 128 | No yellow blobs |
| 256 | Pre-Disaster |
| 512 | Fade Corpse |
| 65536 | Nonsolid corpse |
| 524288 | Ignore player push |
| 1048576 | Act out of PVS |

Includes [Target](#target), [Targetname](#targetname), [Reflection](#reflection), [RenderFields](#renderfields), [Angles](#angles).

## MonsterNoBody

### Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `health` | integer | Initial Health (0 = normal) |  |
| `ent_template` | string | Template (templates/entities.json) |  |
| `model` | studio | Custom Model |  |
| `skin` | integer | Skin |  |
| `m_iClass` | choices | Behave as: 0 = No change, 2 = Player, 3 = Scientist, 11 = Barney, 4 = Human Military, 1 = Machine (Human Military), 5 = Alien Military, 6 = Alien Passive, 7 = Other Alien, 8 = Headcrab, 9 = Bullsquid, 99 = Barnacle, 10 = Animals (rats, roaches), 12 = Player's Bioweapon, 13 = Alien's Bioweapon, 14 = Faction A, 15 = Faction B, 16 = Faction C, 17 = Race X Predator, 18 = Race X Shock, 19 = Player Ally Military, 20 = Human Blackops, 21 = Snark, 22 = Gargantua | 0 |
| `TriggerTarget` | String | TriggerTarget |  |
| `TriggerCondition` | Choices | Trigger Condition: 0 = No Trigger, 1 = See Player, Mad at Player, 2 = Take Damage, 3 = 50% Health Remaining, 4 = Death, 7 = Hear World, 8 = Hear Player, 9 = Hear Combat, 10 = See Player Unconditional, 11 = See Player, Not In Combat | 0 |
| `TriggerAltCondition` | Choices | Second Trigger Condition: 0 = No Trigger, 1 = See Player, Mad at Player, 2 = Take Damage, 3 = 50% Health Remaining, 4 = Death, 7 = Hear World, 8 = Hear Player, 9 = Hear Combat, 10 = See Player Unconditional, 11 = See Player, Not In Combat | 0 |
| `trigger_on_death` | target_destination | Fire on death. In addition to the trigger target |  |
| `is_player_ally` | choices | Is player ally. Enemies become allies of the player, allies become enemies: 0 = No, 1 = Yes | 0 |
| `prisonerto` | choices | Prisoner to. Neither side attacks the other: 0 = Nobody, 3 = Scientist, 11 = Barney, 4 = Human Military, 1 = Machine, 5 = Alien Military, 6 = Alien Passive, 7 = Other Alien, 8 = Headcrab, 9 = Bullsquid, 14 = Faction A, 15 = Faction B, 16 = Faction C, 17 = Race X Predator, 18 = Race X Shock, 19 = Player Ally Military, 20 = Human Blackops | 0 |
| `ignoredby` | choices | Ignored by. Only this class doesn't attack: 0 = Nobody, 3 = Scientist, 11 = Barney, 4 = Human Military, 1 = Machine, 5 = Alien Military, 6 = Alien Passive, 7 = Other Alien, 8 = Headcrab, 9 = Bullsquid, 14 = Faction A, 15 = Faction B, 16 = Faction C, 17 = Race X Predator, 18 = Race X Shock, 19 = Player Ally Military, 20 = Human Blackops | 0 |
| `bloodcolor` | choices | Blood color: 0 = Default, -1 = No blood, 1 = Red, 2 = Yellow | 0 |
| `gibmodel` | studio | Gib model |  |
| `gib_policy` | choices | Gibs: 0 = Depends on the damage, 1 = Preferred, 2 = Avoided | 0 |
| `field_of_view` | string | Field of view. Cosine of half the angle: 0.5 sees 120 degrees, -1 everything, 0 is the usual value |  |
| `soundmask` | integer | Heard sounds. 0 usual, -1 none, otherwise the sum of 1 combat, 2 world, 4 player, 8 carcass, 16 meat, 32 danger, 64 garbage. With 1024 these are removed from the usual ones | 0 |
| `minhullsize` | string | Size, smallest corner. -16 -16 0, empty is the usual size |  |
| `maxhullsize` | string | Size, biggest corner |  |

### Spawnflags

| Flag | Meaning |
| --- | --- |
| 1 | WaitTillSeen |
| 2 | Gag |
| 4 | MonsterClip |
| 16 | Prisoner |
| 128 | No yellow blobs |
| 256 | Pre-Disaster |
| 512 | Fade Corpse |
| 65536 | Nonsolid corpse |
| 524288 | Ignore player push |
| 1048576 | Act out of PVS |

Includes [Target](#target), [Targetname](#targetname), [Reflection](#reflection), [RenderFields](#renderfields), [Angles](#angles).

## MoverBlocking

### Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `ignore_corpses` | choices | Ignore corpses. Moves through dead bodies without touching them: 0 = No, 1 = Yes | 0 |
| `instant_gib_corpses` | choices | Destroy squeezed corpses: 0 = No, 1 = Yes | 0 |
| `handle_tiny_creatures` | choices | Tiny creatures. Cockroaches and hornets: -1 = Block it, 0 = As set for the game, 1 = Get crushed, 2 = Are ignored | 0 |

## MoverEvents

### Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `fireonstart` | target_destination | Fire on start of movement |  |
| `fireonstart_triggerstate` | choices | Fire on start of movement: trigger type: 0 = Off, 1 = On, 2 = Toggle | 0 |
| `fireonstop` | target_destination | Fire on end of movement |  |
| `fireonstop_triggerstate` | choices | Fire on end of movement: trigger type: 0 = Off, 1 = On, 2 = Toggle | 0 |

## OpenEvents

### Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `fireonopening` | target_destination | Fire on start of opening |  |
| `fireonopening_triggerstate` | choices | Fire on start of opening: trigger type: 0 = Off, 1 = On, 2 = Toggle | 0 |
| `fireonclosing` | target_destination | Fire on start of closing |  |
| `fireonclosing_triggerstate` | choices | Fire on start of closing: trigger type: 0 = Off, 1 = On, 2 = Toggle | 0 |
| `fireonopened` | target_destination | Fire when open |  |
| `fireonopened_triggerstate` | choices | Fire when open: trigger type: 0 = Off, 1 = On, 2 = Toggle | 0 |
| `fireonclosed` | target_destination | Fire when closed |  |
| `fireonclosed_triggerstate` | choices | Fire when closed: trigger type: 0 = Off, 1 = On, 2 = Toggle | 0 |

## Parent

### Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `parent` | target_destination | Parent |  |

## PlatSounds

### Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `movesnd` | choices | Move Sound: 0 = No Sound, 1 = big elev 1, 2 = big elev 2, 3 = tech elev 1, 4 = tech elev 2, 5 = tech elev 3, 6 = freight elev 1, 7 = freight elev 2, 8 = heavy elev, 9 = rack elev, 10 = rail elev, 11 = squeek elev, 12 = odd elev 1, 13 = odd elev 2 | 0 |
| `stopsnd` | choices | Stop Sound: 0 = No Sound, 1 = big elev stop1, 2 = big elev stop2, 3 = freight elev stop, 4 = heavy elev stop, 5 = rack stop, 6 = rail stop, 7 = squeek stop, 8 = quick stop | 0 |
| `volume` | string | Sound Volume 0.0 - 1.0 | 0.85 |

## PlayerClass

Includes [Appearflags](#appearflags), [Angles](#angles).

## PlayerUse

### Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `directuse` | choices | Use by the player: 0 = Near and in front of the player, 1 = Only if the player looks at it, 2 = Not through walls | 0 |

## Recharger

### Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `TriggerOnFirstUse` | target_destination | Trigger On First Use |  |
| `TriggerOnEmpty` | target_destination | Trigger On Empty |  |
| `TriggerOnRecharged` | target_destination | Trigger On Recharged |  |
| `CustomJuice` | integer | Amount (0 = skill value) | 0 |

Includes [Targetname](#targetname), [Global](#global).

## Reflection

### Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `reflection` | choices | Reflection: 0 = Render With Reflection, 1 = Do not Reflect, 2 = Draw Only Reflection | 0 |

## RenderFields

### Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `rendermode` | choices | Render Mode: 0 = Normal, 1 = Color, 2 = Texture, 3 = Glow, 4 = Solid, 5 = Additive, 6 = World Glow | 0 |
| `renderamt` | integer | FX Amount (1 - 255) | 255 |
| `rendercolor` | color255 | FX Color (R G B) | 0 0 0 |
| `colormap` | string | TopColor &amp; BottomColor |  |

Includes [RenderFxChoices](#renderfxchoices).

## RenderFxChoices

### Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `renderfx` | choices | Render FX: 0 = Normal, 1 = Slow Pulse, 2 = Fast Pulse, 3 = Slow Wide Pulse, 4 = Fast Wide Pulse, 9 = Slow Strobe, 10 = Fast Strobe, 11 = Faster Strobe, 12 = Slow Flicker, 13 = Fast Flicker, 5 = Slow Fade Away, 6 = Fast Fade Away, 7 = Slow Become Solid, 8 = Fast Become Solid, 14 = Constant Glow, 15 = Distort, 16 = Hologram (Distort + fade) | 0 |

## RepelAlly

### Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `gruntname` | string | Name of the soldier |  |
| `netname` | string | Squad Name |  |

Includes [Monster](#monster), [TalkMonster](#talkmonster).

## Round

### Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `_round` | choices | Round shape:  = No (keep the box), cylinder = Column, pipe = Pipe (hollow), arch = Arch (half pipe), gate = Wall with round opening, ball = Ball, dome = Dome (half ball) |  |
| `_round_axis` | choices | Round: direction:  = Automatic, x = X, y = Y, z = Z (up) |  |
| `_round_segments` | integer | Round: segments (0 = automatic) | 0 |
| `_round_wall` | string | Round: wall thickness (pipe, arch, gate) | 16 |
| `_round_taper` | string | Round: size of the top (column, 0 = cone, 1 = straight) | 1 |

## ScriptedSequence

### Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `m_iszEntity` | string | Target Monster. Name or class, or !activator |  |
| `m_iszPlay` | string | Action Animation |  |
| `m_iszIdle` | string | Idle Animation |  |
| `m_fMoveTo` | choices | Move to Position: 0 = No, 1 = Walk, 2 = Run, 4 = Instantaneous, 5 = No - Turn to Face, 7 = Instantaneous, when the script begins | 0 |
| `m_iszMoveTarget` | string | Move target. Empty is this script |  |
| `moveto_radius` | string | Stop within this distance of the move target | 0 |
| `m_iszAttack` | string | Turn target. Name or class, or !activator. Empty is this script |  |
| `m_fTurnType` | choices | Turn mode: 0 = Match the angle of this script, 1 = Turn to the turn target, 2 = Don't turn | 0 |
| `m_flRadius` | integer | Search Radius | 512 |
| `m_applySearchRadius` | choices | Radius applies to: 0 = Classes, 1 = Names and classes | 0 |
| `m_searchPolicy` | choices | Search the monster by: 0 = Name, then class, 1 = Name, 2 = Class | 0 |
| `required_state` | choices | Required state: 0 = Any, 1 = Idle, 2 = Combat, 3 = Alert, 4 = Idle or alert | 0 |
| `m_requiredFollowerState` | choices | Required follower state: 0 = Any, 1 = Follows the player, 2 = Doesn't follow the player | 0 |
| `m_iPriority` | choices | Priority: 0 = Normal, 4 = Takes the monster from other scripts | 0 |
| `m_interruptionPolicy` | choices | Interrupted by: 0 = Damage, 1 = Nothing, 2 = Death | 0 |
| `m_takeDamagePolicy` | choices | Damage during the script: 0 = Normal, 1 = None, 2 = Not lethal | 0 |
| `m_iszFireOnPossessed` | target_destination | Fire when the monster is taken |  |
| `m_iszFireOnBegin` | target_destination | Fire On Begin Sequence |  |
| `m_iszFireOnAnimStart` | target_destination | Fire when the action animation starts |  |
| `m_targetActivator` | choices | Activator of the targets: 0 = Default (script or nobody), 1 = This script, 2 = The monster, 3 = Activator of this script | 0 |
| `m_iRepeats` | integer | Repeat the action animation | 0 |
| `m_fRepeatFrame` | string | Repeat from frame (0-255) | 0 |
| `m_playFramerate` | string | Speed of the action animation. 1 is the normal speed |  |
| `m_maxMoveFailAttempts` | integer | Teleport after failed moves. 0 is never | 0 |
| `initial_search_delay` | string | Delay before the first search | 1.0 |
| `search_delay` | string | Delay between searches | 1.0 |
| `m_iFinishSchedule` | choices | AI Schedule when done: 0 = Default AI, 1 = Ambush | 0 |
| `master` | string | Master. No search while it is locked |  |

### Spawnflags

| Flag | Meaning |
| --- | --- |
| 4 | Repeatable |
| 8 | Leave Corpse |
| 32 | No Interruptions |
| 64 | Override AI |
| 128 | No Script Movement |
| 256 | Fix anim. transitions |
| 512 | Apply new angles |
| 1024 | Search automatically |
| 4096 | Search only once |
| 8192 | Don't reset the head |
| 16384 | Loop the idle animation |
| 32768 | Remove on interruption |
| 65536 | Don't drop to floor |
| 131072 | Allow stuck |
| 262144 | Keep idle animation without a name |
| 524288 | Allow damage trigger condition |
| 1048576 | Retry without a player nearby |

Includes [Targetname](#targetname), [Targetx](#targetx), [Parent](#parent), [Angles](#angles).

## Sequence

### Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `sequence` | integer | Animation Sequence (editor) |  |

## SoundRadius

### Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `soundradius` | choices | Sound radius: -2 = Small, -1 = Medium, 0 = Normal, 1 = Huge, 2 = Enormous, 3 = Everywhere | 0 |

## TalkMonster

### Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `followage_policy` | choices | Follows the player: 0 = When used, 1 = Only by script, use does nothing, 2 = Only by script, use is declined | 0 |
| `UseSentence` | String | Use Sentence |  |
| `UnUseSentence` | String | Un-Use Sentence |  |
| `RefusalSentence` | String | Refusal Sentence |  |
| `master` | target_destination | Master (prevents following) |  |
| `SpeakAs` | string | Speech Group |  |

### Spawnflags

| Flag | Meaning |
| --- | --- |
| 256 | Pre-Disaster |

## Target

### Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `target` | target_destination | Target |  |

## Targetname

### Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `objecthint` | string | Marker (template in templates/objecthint.json) |  |
| `displayname` | string | Name shown when the player looks at it |  |
| `targetname` | target_source | Name |  |

## Targetx

### Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `delay` | string | Delay before trigger | 0 |
| `killtarget` | target_destination | KillTarget |  |

Includes [Target](#target).

## Trackchange

### Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `train` | target_destination | Train to switch |  |
| `toptrack` | target_destination | Top track |  |
| `bottomtrack` | target_destination | Bottom track |  |
| `message` | target_destination | Fire when at the Bottom |  |
| `netname` | target_destination | Fire when at the Top |  |
| `radius` | integer | Search Radius |  |
| `height` | integer | Vert. Travel Altitude | 0 |
| `width` | integer | Hor. Travel Altitude | 0 |
| `rotation` | integer | Spin amount | 0 |
| `speed` | integer | Move/Rotate speed | 100 |

### Spawnflags

| Flag | Meaning |
| --- | --- |
| 1 | Auto Activate train |
| 2 | Relink track |
| 8 | Rotate Only |
| 16 | Start at Bottom |
| 32 | On/Off Mode |
| 64 | X Axis |
| 128 | Y Axis |

Includes [Targetname](#targetname), [Angles](#angles), [RenderFields](#renderfields), [Global](#global), [PlatSounds](#platsounds).

## Trigger

### Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `master` | target_destination | Master |  |
| `message` | string | Message (set sound too!) |  |

### Spawnflags

| Flag | Meaning |
| --- | --- |
| 1 | Monsters |
| 2 | No Clients |
| 4 | Pushables |
| 8 | Check Angles |
| 16 | All Physics |

Includes [Targetname](#targetname), [Targetx](#targetx), [Parent](#parent), [Filter](#filter).

## TriggerCond

### Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `netname` | string | Triggered only by entity |  |

### Spawnflags

| Flag | Meaning |
| --- | --- |
| 1 | Monsters |
| 2 | No Clients |
| 4 | Pushables |
| 8 | Everything else |

## Weapon

Includes [Targetname](#targetname), [Appearflags](#appearflags), [Angles](#angles).

## ZHLT

### Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `zhlt_lightflags` | choices | ZHLT Lightflags: 0 = Default, 1 = Embedded Fix, 2 = Opaque (blocks light), 3 = Opaque + Embedded fix, 6 = Opaque + Concave Fix | 0 |
| `light_origin` | string | Light Origin Target |  |
| `zhlt_invisible` | choices | Invisible:  = no, 1 = yes |  |
| `zhlt_noclip` | choices | Non solid:  = no, 1 = yes |  |

Includes [Round](#round).

## ZHLT_point

### Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `_fade` | string | ZHLT Fade | 1.0 |
| `_falloff` | choices | ZHLT Falloff: 0 = Default, 1 = Inverse Linear, 2 = Inverse Square | 0 |
