---
sidebar_position: 19
---

# Sound Scripts

Sounds of monsters, items, the player and many other entities have names, for example `Zombie.Pain`. The optional file `sound/soundscripts.json` in the game folder changes the files, volume, range and pitch of these sounds without new code. Format and names are those of [Half-Life Featureful](https://github.com/FreeSlave/halflife-featureful). Without the file, the sounds are the usual ones.

```json
{
    // comments are allowed
    "Zombie.Pain": {
        "waves": ["mymod/zombie_pain1.wav", "mymod/zombie_pain2.wav"],
        "pitch": [90, 105]
    },
    "Scientist.Die": {
        "volume": 0.8,
        "attenuation": "static"
    }
}
```

Every value is optional. What the file does not set keeps its default.

| Key | Values |
| --- | --- |
| `waves` | Up to 10 files below `sound/`, one is picked at random. A name without `/` and `.` is a group of `sentences.txt` (`"SLV_IDLE"`), a name with `!` is a single sentence (`"!HG_ALERT0"`). An empty list silences the sound. |
| `channel` | `auto`, `weapon`, `voice`, `item`, `body` or `static`. A new sound on the same channel of an entity stops the old one. |
| `volume` | 0 to 1 |
| `attenuation` | How fast the sound gets quieter with the distance: `none` (heard everywhere), `norm`, `static`, `idle` (heard only nearby), or a number from 0 to 4 |
| `pitch` | 1 to 255, 100 is the original pitch |

`volume` and `pitch` can be a number or a range, from which a value is picked every time: `[90, 105]`, `"90,105"` or `{ "min": 90, "max": 105 }`.

The game reads the file whenever a map starts. Upper and lower case of the names do not matter.

## Names

Sounds in the column "Based on" pass on their changes: `NPC.AttackHit` changes the claw hits of all monsters that use it, `Zombie.AttackHit` only those of the zombie.

| Entity | Names | Based on |
| --- | --- | --- |
| Several | `NPC.AttackHit`, `NPC.AttackMiss`, `NPC.9MM`, `NPC.9MMSingle`, `NPC.Shotgun`, `NPC.Sniper`, `NPC.GrenadeLaunch`, `NPC.Reload`, `NPC.Crash` (helicopters), `NPC.SpitTouch`, `NPC.SpitHit` | |
| monster_alien_grunt | `AlienGrunt.` `Idle`, `Alert`, `Attack`, `Pain`, `Die`, `LeftFoot`, `RightFoot` | |
| | `AlienGrunt.AttackHit`, `AlienGrunt.AttackMiss` | `NPC.*` |
| monster_alien_slave | `Vortigaunt.` `Idle`, `Alert`, `Pain`, `Die`, `ZapPowerup`, `ZapShoot` | |
| | `Vortigaunt.AttackHit`, `Vortigaunt.AttackMiss` | `NPC.*` |
| monster_alien_controller | `Controller.` `Idle`, `Alert`, `Attack`, `Pain`, `Die` | |
| | `Controller.HeadElectro`, `Controller.ZapElectro` (hits of its balls) | |
| env_extinguisher | `Extinguisher.` `Start`, `Sizzle` | |
| monster_apache | `Apache.` `Rotor`, `FireGun`, `RPG` | |
| monster_barnacle | `Barnacle.` `Alert`, `Bite`, `Chew`, `Die` | |
| monster_barney | `Barney.` `Pain`, `Die`, `FirePistol`, `FirePython` | |
| monster_otis | `Otis.` `Pain`, `Die`, `FireDesertEagle` | |
| monster_recruit, monster_drillsergeant | `Recruit.` and `DrillSergeant.` `Pain`, `Die` | |
| monster_cleansuit_scientist | `CleansuitScientist.Pain` | |
| | `CleansuitScientist.Die` | `CleansuitScientist.Pain` |
| monster_bigmomma | `BigMomma.` `Alert`, `Attack`, `AttackSwing`, `Pain`, `Die`, `Birth`, `LayHeadcrab`, `ChildDie`, `Sack`, `LaunchMortar`, `FootstepLeft`, `FootstepRight` | |
| | `BigMomma.` `AttackHit`, `SpitTouch`, `SpitHit` | `NPC.*` |
| monster_bullchicken | `Bullsquid.` `Idle`, `Alert`, `Pain`, `Die`, `Attack`, `Growl`, `Bite` | |
| | `Bullsquid.SpitTouch`, `Bullsquid.SpitHit` | `NPC.*` |
| monster_cockroach | `Roach.` `Walk`, `Die`, `Smash` | |
| monster_flyer_flock | `FlockingFlyer.` `Idle`, `Alert` | |
| monster_gargantua | `Garg.` `Attack`, `AttackHit`, `AttackMiss`, `Pain`, `Footstep`, `Breath`, `StompSound`, `StompBuzz`, `BeamAttackOn`, `BeamAttackRun`, `BeamAttackOff` | |
| monster_gonome | `Gonome.` `Idle`, `Alert`, `Pain`, `Die`, `AttackHit`, `AttackMiss`, `Bite` | |
| | `Gonome.SpitTouch`, `Gonome.SpitHit` | `NPC.*` |
| monster_pitdrone | `PitDrone.` `Idle`, `Alert`, `Pain`, `Die`, `AttackHit`, `AttackMiss`, `SpikeHitWorld`, `SpikeHitBody` | |
| monster_shockroach | `Shockroach.` `Idle`, `Alert`, `Pain`, `Die`, `Leap`, `Attack`, `Bite` | |
| monster_headcrab | `Headcrab.` `Idle`, `Alert`, `Pain`, `Attack`, `Leap`, `Bite`, `Die` | |
| Hornets | `Hornet.` `Fire`, `Buzz`, `Die` | |
| monster_houndeye | `HoundEye.` `Idle`, `Alert`, `Pain`, `Die`, `Warn`, `Warmup`, `Sonic`, `Anger1`, `Anger2` | |
| monster_human_assassin | `HAssassin.` `Shot`, `Footstep`, `Cloak` | |
| monster_human_grunt | `HGrunt.` `Pain`, `Die` | |
| | `HGrunt.` `9MM`, `Shotgun`, `GrenadeLaunch`, `Reload` | `NPC.*` |
| monster_ichthyosaur | `Ichthyosaur.` `Idle`, `Alert`, `Attack`, `Bite`, `Pain`, `Die` | |
| monster_leech | `Leech.` `Alert`, `Attack` | |
| monster_nihilanth | `Nihilanth.` `Attack`, `BallAttack`, `Recharge`, `PainLaugh`, `Pain`, `Die`, `FriendBeam` | |
| | `NihilanthHVR.` `Zap`, `Electro`, `ZapTouch`, `TeleAttack` (its balls) | |
| monster_osprey | `Osprey.Rotor` | |
| monster_scientist | `Scientist.Pain` | |
| | `Scientist.Die` | `Scientist.Pain` |
| monster_snark | `Snark.` `Bounce`, `Deploy`, `Squeak`, `Die`, `Gibbed` | |
| monster_tentacle | `Tentacle.` `Flies`, `Squirm`, `Sing`, `Roar`, `Search`, `Swing`, `HitSilo`, `HitDirt`, `HitWater` | |
| monster_turret, monster_miniturret, monster_sentry | `Turret.` `Alert`, `Deploy`, `Undeploy`, `Ping`, `SpinUpCall`, `Spinup` (loop), `SpinDownCall`, `Shoot`, `Die` | |
| | `MiniTurret.Shoot`, `Sentry.Shoot` | `NPC.9MMSingle` |
| monster_male_assassin | `Massn.` `Pain`, `Die` (both empty) | |
| | `Massn.` `9MM`, `Sniper`, `GrenadeLaunch`, `Reload` | `NPC.*` |
| monster_shocktrooper | `ShockTrooper.` `Fire`, `Pain`, `Die` | |
| monster_human_grunt_ally | `HGruntAlly.` `Pain`, `Die`, `CallMedic`, `M249`, `ReloadM249` | |
| | `HGruntAlly.` `9MM`, `Shotgun`, `GrenadeLaunch`, `Reload` | `NPC.*` |
| monster_human_torch_ally | `TorchGrunt.` `Pain`, `Die`, `CallMedic` | `HGruntAlly.*` |
| | `TorchGrunt.` `DesertEagle`, `ReloadDesertEagle` | `NPC.*` |
| monster_human_medic_ally | `MedicGrunt.` `Pain`, `Die`, `CallMedic` | `HGruntAlly.*` |
| | `MedicGrunt.` `DesertEagle`, `ReloadDesertEagle`, `Handgun`, `Reload` | `NPC.*` |
| | `MedicGrunt.Heal` | |
| monster_panthereye | `PantherEye.` `Idle`, `Die`, `Attack`, `LeapAttack` | |
| | `PantherEye.AttackHit`, `PantherEye.AttackMiss` | `NPC.*` |
| monster_floater | `Floater.` `Pain`, `Howl`, `Bloat`, `Explode` | |
| monster_civilian | `Civilian.` `Pain`, `Die` | |
| monster_robogrunt | `RGrunt.` `Die`, `Pain`, `Spark` | |
| | `RGrunt.` `Reload`, `9MM`, `GrenadeLaunch`, `Shotgun` | `NPC.*` |
| monster_archer | `Archer.` `Alert`, `Bite`, `Pain`, `Die`, `ZapPowerup`, `Electro` | |
| monster_kingpin | `Kingpin.` `Idle`, `Alert`, `Pain`, `Die`, `AttackHit`, `AttackMiss`, `TeleportEnter`, `TeleportExit`, `Escape`, `EscapeEnd`, `PlasmaClusterAttack`, `PlasmaBall.Impact`, `PlasmaBall.Ambience`, `PlasmaCluster.Start`, `PlasmaCluster.Burst`, `PlasmaCluster.Zap` | |
| monster_alien_tor | `Tor.` `Attack`, `Idle`, `Alert`, `Pain`, `Die`, `LeftFoot`, `RightFoot`, `Slam`, `Shoot`, `Summon`, `SummonPortal`, `SummonSpawn`, `AttackHit`, `AttackMiss` | |
| monster_flybee | `Flybee.` `Idle`, `Alert`, `Attack`, `Bite`, `Pain`, `Die`, `Beam`, `Zap`, `Electro` | |
| monster_robocop | `RoboCop.` `Die`, `Charge`, `Fist`, `Laser`, `Step`, `Spark` | |
| monster_stukabat | `Stukabat.` `Attack`, `AttackHit`, `AttackMiss`, `Flap`, `BombHit`; `Idle`, `Alert`, `Pain`, `Die` are silent unless defined | |
| monster_babygarg | `BabyGarg.` `Idle`, `Alert`, `Attack`, `AttackHit`, `AttackMiss`, `Pain`, `Die`, `Footstep`, `Breath`, `StompSound`, `BeamAttackOn`, `BeamAttackRun`, `BeamAttackOff` | |
| monster_hwgrunt | `HWGrunt.` `Pain`, `Die`, `Shoot`, `Spinup`, `Spindown` | |
| monster_alien_voltigore | `Voltigore.` `Idle`, `Alert`, `Pain`, `Die`, `BeamAttack` | |
| | `Voltigore.AttackHit`, `Voltigore.AttackMiss` | `NPC.*` |
| monster_alien_babyvoltigore | `BabyVoltigore.` `Attack`, `Footstep` | |
| | `BabyVoltigore.` `Idle`, `Alert`, `Pain`, `Die` | `Voltigore.*` |
| | `BabyVoltigore.AttackHit`, `BabyVoltigore.AttackMiss` | `NPC.*` |
| monster_pitworm | `PitWorm.` `Idle`, `Alert`, `Pain`, `Die`, `Blast`, `Swipe`, `Shoot`, `HitGround` | |
| | `PitWorm.AttackHit` | `NPC.AttackHit` |
| monster_geneworm | `GeneWorm.` `Idle`, `Die`, `Entry`, `Attack1`, `Attack2`, `Attack3`, `BeamAttack`, `BigPain1`, `BigPain2`, `BigPain3`, `BigPain4`, `EyePain`, `LaunchSpawn` | |
| env_genewormspawn | `GeneWorm.Spawn` | |
| trigger_geneworm_hit | `GeneWorm.AttackHit` | `NPC.AttackHit` |
| xen_tree | `XenTree.AttackHit`, `XenTree.AttackMiss` | `NPC.*` |
| monster_zombie | `Zombie.` `Idle`, `Alert`, `Attack`, `Pain` | |
| | `Zombie.AttackHit`, `Zombie.AttackMiss` | `NPC.*` |

### Silent sounds

These sounds have no files of their own, as in the original game. `sound/soundscripts.json` can give them some:

`Zombie.Die`, `HAssassin.Pain`, `HAssassin.Die`, `Leech.Pain`, `Leech.Die`, `Turret.Pain` (all turrets), `Barnacle.Pain`, `Tentacle.Pain`, `Apache.Pain`, `Osprey.Pain`, `RoboCop.Pain`, `PantherEye.Alert`, `PantherEye.Pain`, `Floater.Alert`, `Floater.Idle`, `Archer.Idle`, `AirTank.Refill`, `ItemSoda.Drink`

### Sounds of one kind of entity

| Name | Based on |
| --- | --- |
| `Babycrab.` `Idle`, `Alert`, `Pain`, `Attack`, `Leap`, `Bite`, `Die` | `Headcrab.` |
| `AlienGrunt.Fire` | `Hornet.Fire` |
| `HGruntAlly.M249` | `NPC.M249` |
| `Barney.FirePython` | `NPC.Python` |
| `HandGrenade.Bounce` | `Grenade.Bounce` |
| `Apache.Crash`, `Osprey.Crash` | `NPC.Crash` |

`Cloaking.Start` is played when a monster with `cloaking` in its entity template disappears; it has no sound of its own.

`PassiveRegen.Update` and `ActiveRegen.Update` are played with each step of regeneration from an entity template; they have no sound of their own.

### Player, items and objects

| Entity | Names | Based on |
| --- | --- | --- |
| Player | `Player.` `Pain`, `Death`, `FallBodySplat`, `UnderwaterExhale`, `Undrown`, `EmergeInhale`, `Wade`, `Use`, `UseDeny`, `TrainUse`, `FlashlightOn`, `FlashlightOff`, `NVGOn`, `NVGOff` | |
| | `SprayCan.Paint` | |
| Ammunition and weapons | `Ammo.Pickup`, `Weapon.Drop`, `Item.Materialize` (respawn in multiplayer) | |
| | `Weapon.Pickup`, `Battery.Pickup` | `Item.Pickup` |
| weapon_eagle, weapon_sniperrifle | `Eagle.LaserOn`, `Eagle.LaserOff`, `SniperRifle.Zoom` | |
| weapon_knife, weapon_pipewrench | `Knife.` and `PipeWrench.` `HitBody`, `HitWall`, `BigHitBody` | |
| weapon_shockrifle | `ShockRifle.Fire`, `ShockRifle.Recharge`, `ShockRifle.Discharge` | |
| weapon_sporelauncher | `SporeLauncher.Fire`, `SporeLauncher.AltFire`, `SporeLauncher.Reload`, `SporeLauncher.Pet` | |
| weapon_displacer | `Displacer.Fire`, `Displacer.Spin`, `Displacer.SpinTeleport`, `Displacer.Teleport`, `Displacer.Empty` | |
| weapon_grapple | `Grapple.Fire`, `Grapple.Release`, `Grapple.Pull`, `Grapple.Impact`, `Grapple.Cough`, `Grapple.Bite` | |
| trigger_xen_return | `XenReturn.Teleport` | |
| item_healthkit, item_sodacan, item_airtank | `HealthKit.Pickup`, `ItemSoda.Bounce`, `AirTank.Supply`, `AirTank.Deny` | |
| item_antidote, item_radiation, item_adrenaline | `Antidote.Pickup`, `Antirad.Pickup`, `Adrenaline.Pickup`; use: `Player.AntiradUse`, `Player.AdrenalineUse` | |
| item_pickup, item_flashlight, item_nvgs | `Inventory.Pickup`, `Flashlight.Pickup` | `Item.Pickup` |
| func_healthcharger, item_healthcharger | `WallHealth.` `Deny`, `Start`, `ChargingLoop`, `Recharge`; the item also `Deploy` | |
| func_recharge, item_recharge | `SuitRecharge.` `Deny`, `Start`, `ChargingLoop`, `Recharge`; the item also `Deploy` | `Recharge` is silent without the file |
| item_eyescanner | `EyeScanner.` `Beep`, `Granted`, `Denied`, `GrantedSentence`, `DeniedSentence` | the sentences are silent without the file |
| item_nuclearbomb | `NuclearBomb.` `On`, `Off`, `Ticking` | |
| Grenades | `Grenade.Bounce`, `BaseGrenade.Debris`, `SatchelCharge.Bounce` | |
| monster_tripmine | `TripmineGrenade.` `Deploy`, `Charge`, `Activate` | |
| Projectiles | `RPG.RocketIgnite`, `Crossbow.BoltHitBody`, `Crossbow.BoltHitWorld` | |
| spore, ammo_spore | `Spore.Bounce`, `Spore.Impact`, `Spore.Ammo`, `Spore.AmmoPuke` | `AmmoPuke` is silent without the file |
| shock_beam | `ShockBeam.Impact` | |
| displacer_ball | `DisplacerBall.Impact`, `DisplacerBall.Explode` | |
| op4mortar, mortar_shell | `Op4Mortar.Rotate`, `Op4Mortar.Launch`, `Op4Mortar.Fly` | |
| func_breakable, func_physbox | Damage: `Breakable.` `Wood`, `Flesh`, `Metal`, `Concrete`, `Glass`, `Computer`, `Spark` | |
| | Breaking: `Breakable.` `BustWood`, `BustFlesh`, `BustMetal`, `BustComputer`, `BustGlass`, `BustConcrete`, `BustRocks`, `BustCeiling` | |
| func_pushable | `Pushable.Move` | |
| func_light | `FuncLight.Break`, `FuncLight.Spark` | |
| func_mortar_field | `Mortar.Launch` | |
| env_warpball | `WarpBall.Start`, `WarpBall.Flash` | |
| trigger_jump | `TriggerJump.Self`, `TriggerJump.Other` | Silent without the file |
| env_rope, env_electrified_wire | `Rope.Grab`, `Rope.Creak` | |
| Several | `DoSpark`, `Object.EnterWater`, `Object.LeaveWater`, `NPC.Gibbed`, `NPC.BodyDrop_Heavy`, `NPC.BodyDrop_Light`, `NPC.SwishSound`, `Material.Spark` | |

The sounds of doors, trains, platforms and buttons are not in this list, because the mapper chooses them for each entity. Shots and reloading of the player's weapons are not in the list yet.

## Notes

Other names in the file have no effect. Some entities change the pitch on their own in addition: each scientist and vortigaunt has its own voice, baby headcrabs sound higher, and snarks and rotors change their pitch over time. Give rotors only one file, the game plays the others only at the start.

## Finding errors

- The console command `dump_soundscripts` prints all sounds of the current map with their values, `dump_soundscripts zombie` only those that begin with `zombie`. Values from the file are marked with `(file)`.
- If the file has an error, the host of the game sees a notice in the center of the screen, and the console shows the name and the reason. A wrong volume, range or pitch is left out. If the file is not valid JSON or has unknown keys, it is not used at all.
