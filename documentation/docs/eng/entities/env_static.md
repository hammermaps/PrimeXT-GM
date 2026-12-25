# env_static
An entity for placing studio models on a map. Use it for static models without animation to improve performance and reduce the amount of data the server sends to the client over the network. Use env_model in other cases. This entity cannot be used with the parent system.

## Properties
- **`Pitch Yaw Roll`** - Model angles
- **`Model`** - Path to the model file
- **`Skin`** - Model skin number
- **`Body`** - Submodel number
- **`Scale`** - Model scale (the scale factor affects all three axes)
- **`Sequence`** - Animation number
- **`Frame`** - Model frame number
- **`Colormap`** - Color values for the model's custom textures
- **`Disable normals smoothing`** - Disable normal smoothing (0 - enabled, 1 - disabled). Use for models with incorrect normals or to create sharp edges (flat shading)
- **`Model selfshadowing`** - Allow model self-shadowing (0 - disabled, 1 - enabled). Improves visual quality. Works with lightmaps and vertex lighting
- **`Bake lightmap on model`** - Use a lightmap on the model (0 - disabled, 1 - enabled). This experimental option is disabled by default because the current implementation produces poor quality and is not recommended.

## Spawnflags
- **`Solid`** - Enables model collision (interaction with other physical objects and the player). If the model has a collision shape, it is used, otherwise the visible triangles.
- **`Solid if the model has a collision shape`** - Like `Solid`, but models without a collision shape stay passable. See [pxmap2mdl](../tools/pxmap2mdl.md#the-collision-shape).
- **`Drop to Floor`** - Lowers the model to floor level when it spawns if it is above the floor
- **`Disable shadow (for lightmap)`** - Disables static shadows from the model during map compilation
- **`Disable vertex lighting`** - Disables vertex lighting (when no lightmap is used)
- **`Disable shadow (for dynamic lights)`** - Disables model shadows from dynamic light sources

:::tip Tip
PrimeXT has optimized studio models and expanded their limits. When using models from other GoldSrc/Xash3D games, combine models from multiple bodygroups into one by decompiling and recompiling the model to get correct map collision. Otherwise, collision is calculated from the first bodygroup (as of February 2022).
:::
