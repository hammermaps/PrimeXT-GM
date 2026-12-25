# item_healthcharger

An animated charger for a wall that gives health while a player holds the use key. The arm comes out when a player is near and turns to the player. [func_healthcharger](func_healthcharger.md) is the same as a brush.

## Properties

- **`Trigger On First Use`** (`TriggerOnFirstUse`) - Fired once, when a player takes the first charge
- **`Trigger On Empty`** (`TriggerOnEmpty`) - Fired when nothing is left
- **`Trigger On Recharged`** (`TriggerOnRecharged`) - Fired when it is full again
- **`Amount`** (`CustomJuice`, also `capacity`) - How much it gives in all. `0` uses the skill value
- **`Alternative Model`** (`model`) - Normally `models/health_charger_body.mdl`
- **`Collision`** (`collision_type`) - `0` uses a narrow box, `1` the box of the model. The arm turns smoothly only with `0`
- **`Template`** (`ent_template`) - See [entity templates](../entity_templates.md)

## Notes

- Place it directly in front of the wall. The arm points along the angle of the entity.
- The model is not part of PrimeXT. It comes from the PlayStation 2 version of Half-Life and has a second model for the tank, whose liquid shows how much is left (visual `WallHealth.Tank`).
- If a door closes against the narrow box, the box becomes smaller and the door goes on.
- An own model needs the same sequences. If one is missing, the charger still works and skips the movement.
- It fills up by itself only in multiplayer.
