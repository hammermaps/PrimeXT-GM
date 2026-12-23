# game_player_hurt

When activated, this entity damages the player. It works similarly to **trigger_hurt**, but damages the player according to their actions rather than their location.
It can also heal the player. To do so, specify a negative value in the **`Damage to Apply`** property. A button that damages the player when pressed is a simple example of how to use game_player_hurt. You can also restrict game_player_hurt to one team by using a [game_team_master](./game_team_master) object.

## Properties

- **`Name`** - Entity name
- **`Damage to apply`** - Percentage of health to remove. Use a negative value to add health (heal)
- **`Master`** - Name of a **multisource** or **game_team_master** object

## Spawnflags

- **`Remove on fire`** - If checked, **game_player_hurt** is removed after activation
