# game_team_set

When activated, changes the team index in the **game_team_master** entity to the team index of the player who activated it.

## Properties

- **`Name`** - Entity name
- **`Target`** - Name of the **game_team_master** entity whose team index should be changed
- **`Delay before trigger`** - Time in seconds before the team index is changed
- **`KillTarget`** - Name of the entity to remove after **game_team_set** is activated
- **`Master`** - Name of a multisource or game_team_master entity

## Spawnflags

- **`Remove on fire`** - If checked, this entity is removed after activation
- **`Clear team`** - Sets the target **game_team_master**'s team to none instead of the activator's team
