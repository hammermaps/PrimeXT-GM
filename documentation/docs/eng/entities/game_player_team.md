# game_player_team

This entity lets the player who activates it change teams (if teamplay is configured on the server).

## Properties

- **`Name`** - Entity name
- **`Game_team_master to use`** - Name of the game_team_master object that specifies the new team
- **`Master`** - Name of a **multisource** or **game_team_master** object

## Spawnflags

- **`Remove on fire`** - If checked, **game_player_team** is removed after activation
- **`Kill player`** - If checked, the player is killed when changing teams
- **`Gib player`** - If checked, the player is gibbed when changing teams
