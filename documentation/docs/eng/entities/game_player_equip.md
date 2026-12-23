# game_player_equip

This entity defines the starting weapons and items given to a player when they join the game.
If you place this object on the map, players will have only the weapons and items specified in it.
If you activate this object for only one team (using [game_team_master](./game_team_master)), players on the other team will receive armor only.

## Properties

- **`Name`** - Entity name
- **`Team Master`** - Name of a multisource or game_team_master object

## Spawnflags

- **`Use only`** - If checked, weapons and other items are given only when "Use" is pressed
