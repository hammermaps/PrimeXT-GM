# trigger_gravity_field

Creates an area of altered gravity on the map. Unlike **trigger_gravity**, it restores normal gravity when an entity leaves the trigger.

## Properties

- **`Name`** - Entity name
- **`Parent`** - Name of the entity this object will be attached to
- **`Gravity Factor`** - Gravity factor as a percentage of the global sv_gravity value, in the range 0–1

## Notes

- In theory, this entity has the full set of properties available to trigger_inout. In practice, changing gravity for NPCs may cause problems because most rarely leave the ground. This property does not work for physics objects because PhysX only allows gravity to be set for the whole scene, not for individual objects.
- The gravity factor is applied to the global **sv_gravity** value in the range 0–1. For example, if **sv_gravity** is 800, a factor of **0.5** gives gravity of 400, and **0.25** gives gravity of 200.
- PhysX does not account for this trigger type when calculating gravity, at least currently.
