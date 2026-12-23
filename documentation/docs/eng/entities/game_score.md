# game_score

This object adds or subtracts points from a player or team.

## Properties

- **`Name`** - Entity name
- **`Points to add (+/-)`** - Number of frags to add or subtract
- **`Master`** - Name of a **multisource** or **game_team_master** object

## Spawnflags

- **`Allow negative`** - If checked, subtracting frags can reduce the score below zero
- **`Team points`** - If checked, points are added to or subtracted from the entire team of the player who activated **game_score**
