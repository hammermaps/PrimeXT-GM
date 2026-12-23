# game_team_master

This object acts as a relay, allowing another object to be activated only by a specific team.

## Properties

- **`Name`** - If **game_team_master** is used as a relay, give it a name so it can be activated by a button or another trigger
- **`Target`** - If game_team_master is used as a relay, the object with the name specified here will be activated
- **`Delay before trigger`** - Time in seconds before activating the object specified by "Target"
- **`KillTarget`** - If game_team_master is used as a relay, the object with the name specified here will be removed
- **`Trigger state`** - Switch state (see [trigger state](#trigger-state))
- **`Team index`** - Team allowed to activate the object specified by "Target" ("1" - terrorists, "2" - counter-terrorists,  
"-1" - no team; use the **`Any team until set`** spawnflag to allow every team while the index is -1)
- **`Master`** - Name of a multisource or game_team_master object

## Spawnflags

- **`Remove on fire`** - If checked, this entity is removed after activation
- **`Any team until set`** - While the team index is -1, any team can activate the entity (the first **Set** activation assigns the activator's team)

## Trigger state

- **on** - Works only to turn an object on; applies only to an object that is off
- **off** - Works only to turn an object off (for example, turns off a lit lamp or playing sound)
- **toggle** - Activates the object regardless of its state
