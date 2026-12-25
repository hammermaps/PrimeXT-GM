# env_mirror

Brush that is a real mirror whatever texture it has. It can be turned off and on, then the texture is visible. A thin plate is best: the two large sides reflect, the narrow ones don't.

Each visible mirror draws the scene again, so use them rarely. Textures with a name that begins with `mirror` or `reflect` are mirrors, too, but always active.

Maps for featureful have a glass and a copy of the room behind it, which only models are added to. Here everything is reflected, so the room behind it is not needed and `radius` has no effect.

## Properties

- **`Render mode while off`** (`rendermode`), **`FX amount while off`** (`renderamt`) - Look of the brush without the mirror
