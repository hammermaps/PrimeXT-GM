# env_foliage
A tree, bush, flower or other plant. The renderer draws all plants with the same model together and uses simpler versions in the distance, so thousands of them are possible. They sway in the wind, receive dynamic lights and cast shadows.

Plants have no collision and aren't sent over the network. They can't be triggered, moved or parented. Add a clip brush where the player shouldn't walk through a trunk. The map compiler doesn't bake their shadows into the lightmap.

To cover whole areas, use [vegetation profiles](../vegetation.md) instead of single entities.

## Properties
- **`Pitch Yaw Roll`** - Only the yaw angle is used
- **`Model`** - Path to the model file. See [how to build a model](../vegetation.md#own-models)
- **`Scale`** - Model scale

## Spawnflags
- **`Disable shadow`** - The plant doesn't cast shadows from dynamic lights and the sun
