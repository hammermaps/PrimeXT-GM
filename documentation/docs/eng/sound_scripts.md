---
sidebar_position: 19
---

# Sound Scripts

Sounds of monsters have names, for example `Zombie.Pain`. The optional file `sound/soundscripts.json` in the game folder changes the files, volume, range and pitch of these sounds without new code. Format and names are those of [Half-Life Featureful](https://github.com/FreeSlave/halflife-featureful). Without the file, the sounds are the usual ones.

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
| Several | `NPC.AttackHit`, `NPC.AttackMiss`, `NPC.9MM`, `NPC.Shotgun`, `NPC.GrenadeLaunch`, `NPC.Reload` | |
| monster_alien_grunt | `AlienGrunt.` `Idle`, `Alert`, `Attack`, `Pain`, `Die`, `LeftFoot`, `RightFoot` | |
| | `AlienGrunt.AttackHit`, `AlienGrunt.AttackMiss` | `NPC.*` |
| monster_alien_slave | `Vortigaunt.` `Idle`, `Alert`, `Pain`, `Die`, `ZapPowerup`, `ZapShoot` | |
| | `Vortigaunt.AttackHit`, `Vortigaunt.AttackMiss` | `NPC.*` |
| monster_alien_controller | `Controller.` `Idle`, `Alert`, `Attack`, `Pain`, `Die` | |
| monster_barnacle | `Barnacle.` `Alert`, `Bite`, `Chew`, `Die` | |
| monster_barney | `Barney.` `Pain`, `Die`, `FirePistol`, `FirePython` | |
| monster_bigmomma | `BigMomma.` `Alert`, `Attack`, `AttackSwing`, `Pain`, `Die`, `Birth`, `LayHeadcrab`, `ChildDie`, `Sack`, `LaunchMortar`, `FootstepLeft`, `FootstepRight` | |
| | `BigMomma.AttackHit` | `NPC.AttackHit` |
| monster_bullchicken | `Bullsquid.` `Idle`, `Alert`, `Pain`, `Die`, `Attack`, `Growl`, `Bite` | |
| monster_gargantua | `Garg.` `Attack`, `AttackHit`, `AttackMiss`, `Pain`, `Footstep`, `Breath`, `StompSound`, `BeamAttackOn`, `BeamAttackRun`, `BeamAttackOff` | |
| monster_headcrab, monster_babycrab | `Headcrab.` `Idle`, `Alert`, `Pain`, `Attack`, `Leap`, `Bite`, `Die` | |
| monster_houndeye | `HoundEye.` `Idle`, `Alert`, `Pain`, `Die`, `Warn`, `Warmup`, `Sonic`, `Anger1`, `Anger2` | |
| monster_human_assassin | `HAssassin.` `Shot`, `Footstep`, `Cloak` | |
| monster_human_grunt | `HGrunt.` `Pain`, `Die` | |
| | `HGrunt.` `9MM`, `Shotgun`, `GrenadeLaunch`, `Reload` | `NPC.*` |
| monster_scientist | `Scientist.Pain` | |
| | `Scientist.Die` | `Scientist.Pain` |
| monster_zombie | `Zombie.` `Idle`, `Alert`, `Attack`, `Pain` | |
| | `Zombie.AttackHit`, `Zombie.AttackMiss` | `NPC.*` |

Other names in the file have no effect. Some entities change the pitch on their own in addition: each scientist and vortigaunt has its own voice, and baby headcrabs sound higher.

## Finding errors

- The console command `dump_soundscripts` prints all sounds of the current map with their values, `dump_soundscripts zombie` only those that begin with `zombie`. Values from the file are marked with `(file)`.
- If the file has an error, the host of the game sees a notice in the center of the screen, and the console shows the name and the reason. A wrong volume, range or pitch is left out. If the file is not valid JSON or has unknown keys, it is not used at all.
