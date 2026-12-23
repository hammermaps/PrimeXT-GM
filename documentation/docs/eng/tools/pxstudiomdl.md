---
sidebar_position: 1
---
# pxstudiomdl
This model compiler is derived from the `Paranoia 2 Savior studiomdl` compiler, but includes new model features, higher limits, and several bug fixes. It is designed for Xash3D and PrimeXT, but is also compatible with GoldSrc. The compiler is available as part of the PrimeXT build, in the `sdk` directory (the `sdk/` directory next to the game directory `primext/`).

## Features
- Supports texture tiling on models (PrimeXT/Xash3D only)
- Supports fake texture tiling for GoldSrc (up to four texture repeats)
- Supports full-color textures in TGA, BMP, PNG, and DDS formats
- Generates transparency for embedded textures when the source textures have an alpha channel
- Supports bone weighting
- Supports procedural bone animation (jiggle bones)
- Higher limits on the number of vertices in a model and SMD file
- Automatically replaces missing textures with a placeholder texture
- Can compile SMD files directly, without manually creating a QC file (if the model has no animations)

## QC Command Reference
:::danger Warning
None of the commands should start with an uppercase letter, as this will cause compilation errors.
:::

- `$modelname <name>.mdl` - Sets the model name
- `$cd <path>` - Tells the compiler where to find the model source files. Use `$cd ".\"` to specify the current folder. For an absolute path, use this example: `$cd "C:\Users\Admin\Desktop\model_sources"`  
- `$texrendermode <texture name> <render mode>` - Sets the render mode for the specified texture.
  Available render modes:
  - **additive**
  - **masked**
  - **masked_solid**
  - **fullbright**
  - **smooth**
  - **nosmooth**
  - **alpha2coverage**
  - **noalpha2coverage**

:::tip Tip
If you need two render modes on the same texture, add a separate entry for each one; you cannot put `masked` and `additive` on the same line.
```
$texrendermode body.bmp masked  
$texrendermode body.bmp additive
```
:::

- `$gamma <value>` - Changes the gamma in all your texture files. The default initial value is 1.8. Increase it for a darker result and decrease it for a brighter result.
- `$origin <x> <y> <z>` - Offsets the model origin. This parameter is used to fine-tune the model.
- `$eyeposition <x> <y> <z>` - For single-player monsters, specifies the eye position relative to the model origin.
- `$cdtexture ".\"` - Specifies the path to textures when they are not in the model folder.
- `$cliptotextures` - Disables shrinking textures to the UV map bounds. This can help eliminate texture seams. Disabling this flag allows fake texture tiling in GoldSrc.
- `$fixedcoords` - Enables floating-point texture coordinates (without tiling). Xash3D only.
- `$freecords` or `$freecoords` - Enables floating-point texture coordinates (with tiling). Xash3D only.
- `$boneweights` - Applies bone weighting to the model. Keep the model source files when using this command, as decompilation may not be possible. Xash3D only.
- `$scale <scale>` - Model scale; the default is always 1.
- `$scale_x, $scale_y, $scale_z` - Scales the model along individual axes. Use with care.
- `$body <mesh name> <SMD filename>` - Adds a mesh to the model. Example: `$body "head" "barney"`
- `$bodygroup <group name>` - Allows your model to have interchangeable parts, generating different parts in the model.
- `$flags <flag number>` - Adds a special effect or other modification to the model. Possible flags are listed in the table below. To add multiple flags, add their values with a calculator and enter the result as the flag number.

| Flag number | Description |
|-------------|-------------|
| 1 | Quake1 rocket trail + dynamic light. An orange-to-gray particle trail is created only while the model is moving (not animating). The dynamic light stays on until the model is removed from the game, so use this only for things like weapon projectiles. |
| 2 | Quake1 grenade smoke trail. A trail is created only while the model is moving (not animating). |
| 4 | Quake1 Gib blood trail. A trail is created only while the model is moving (not animating). |
| 16 | Continuously emits green particles outward from side to side until the model is removed from the game. |
| 32 | Zombie blood |
| 64 | Quake 1 Death Knight slicing effect. Like the Scrag's saliva effect, but with orange and yellow particles. |
| 128 | Blurred purple trail |
| 256 | Reduces shadows on the model by about 50%. Useful for flying models or models that benefit from softer shadows, such as cartoon-style models. |
| 512 | Makes the model use hitboxes for collision instead of the standard bounding box |
| 1024 | Continuously lights the model directly from the light entity, regardless of its position on the map. |

- `$texturegroup` - Allows your model to have interchangeable textures. This is used for things like changing clothing textures. Put all the original textures on one line, then put the replacement textures on a second or subsequent line.
Example:
```
$texturegroup arm
{  
{ "newarm.bmp" "handback.bmp" "helmet.bmp" }  
{ "newarm(dark).bmp" "handback(dark).bmp" "helmet(dark).bmp" }  
}
```

- `$renamebone <old name> <new name>` - Renames any bone in your skeleton. This is mainly used to fix mismatched skeleton bone names between SMD files.
Example: `$renamebone "Bip01 R Calf" "Bip01 R Leg1"`
- `$attachment <attachment number> <bone name> <X> <Y> <Z>` - Defines a point attached to a specified bone. It can then be used to play various effects or to retrieve the point's coordinates from game code. Coordinates `X,Y,Z` specify the point's offset from the bone.
Example: `$attachment 0 "bip01 R hand" 25 0 5`
- `$hbox <hitgroup number> <bone name> <X> <Y> <Z> <X2> <Y2> <Z2>` - By default, the compiler checks for a $hbox line. If none is present, it automatically creates hitboxes on every bone, using the skinned mesh attached to it as an approximate size. When you use this command, hitboxes are created only on bones with declared $hbox lines. $hbox is also used to edit hitbox size and damage groups.

:::tip Tip
Blender users who create their bones from scratch instead of importing them may have problems with automatic hitbox generation because the bone coordinate orientation differs.
:::

The first and second XYZ coordinates are the opposite corners of the hitbox in bone-local space. To get initial hitbox coordinates for editing, you can have the compiler write them to a text file with the -h command, for example: `pxstudiomdl.exe -h mymodel.qc >hitboxes.txt`  
Hitboxes are divided into several groups (hitboxes always start in group 0 by default). Groups determine different animation action tags using activities and also apply a damage multiplier (this behavior can be changed in game code).
You can also create your own activities by editing the code.

| Hitbox group number | Group description | Special animations |
|---------------------|------------------|--------------------|
| 0                   | Generic          | ACT_FLINCH_HEAD    |
| 1                   | Head             | -                  |
| 2                   | Chest            | -                  |
| 3                   | Stomach          | ACT_DIE_GUTSHOT    |
| 4                   | Left arm         | ACT_FLINCH_LEFTARM |
| 5                   | Right arm        | ACT_FLINCH_RIGHTARM|
| 6                   | Left leg         | ACT_FLINCH_LEFTLEG |
| 7                   | Right leg        | ACT_FLINCH_RIGHTLEG|

- `$controller <ID#> "<bone name>" <controller axis> <axis limit 1> <axis limit 2>` - A controller changes a bone's rotation or movement. It is commonly used to rotate an NPC's head or torso, a helicopter gun, or to animate a mouth from sound attached to the model entity (lip sync). ID is the controller's unique identifier.
:::tip Tip
There are two types of axes: rotational, such as **XR, YR** and **ZR**, and linear, such as **X, Y, Z**. Controller bones inherit their local axis from the **parent bone**, so if your controller does not rotate as desired, you may need to create a parent bone with a different orientation. Controller axes define the range of motion.
Example: `$controller 0 "Bip01 Head" XR -60 60`
:::

- `$sequence "<animation name>" "<animation SMD filename>" <keywords>` - Adds an animation to the model. Separate all keywords with spaces. The table below lists all keywords.

| Keyword | Description |
|---------|-------------|
| `fps <number>` | Sets the animation playback rate in frames per second after the animation name |
| `loop` | Specifies that the animation should loop |
| `event { <event number> <argument 1> <argument 2> }` | Specifies which event is triggered when the animation starts. The full list of activities, events, and their arguments is available in another article or in the game code. |
| `rotate <number>` | Animation rotation angle |
**Example:**
`$sequence "die" "die" fps 24 ACT_DIE_HEADSHOT { event 1000 1 }` - Plays the player's death animation from a headshot, triggering an event that kills the character on frame 1.

- `$root <bone name>` - Specifies which bone is used as the "root" bone when there are multiple root bones without parents.
- `$keepfreebones` - Disables automatic removal of bones that have no geometry attached. This can be useful for applying different models to shared animations.
- `$collapsebones` - Removes bones that have no geometry attached
- `$collapseboneaggressive` - Forcefully removes bones that have no geometry attached (stricter mode)

## The $jigglebone Command
This command has its own section because it is fairly extensive. When applied to a bone, the game engine dynamically simulates its physics during gameplay, allowing realistic secondary motion such as swaying antennas, soft flesh, dangling ears, keychains, flags, and capes.

Oscillations are simulated by setting *stiffness* and *damping* values. Stiffness: a low value such as 10 produces broad, slow motion, while 500 produces very fast motion with a small amplitude. Valid values range from 1 to 1000.

Damping is a measure of resistance to oscillation. A value of zero means the oscillations do not decay. A damping value of 10 makes them decay almost immediately. Valid values range from 0 to 10.

Procedural bone gravity is local, not the global gravity that affects physical objects, and acts along the bone's +Y axis (+Z depending on the model editor).

This command uses the following syntax:
```
$jigglebone <bone name> {
	<property group> {
		<property> <value> [<value>]
		…
	}
}
```

The command has several property groups, listed below.
:::danger Important
The property groups below can be combined, with some exceptions: `is_rigid` and `is_flexible` cannot be used together. Likewise, `has_base_spring` and `is_boing` cannot be used together.
:::

### The `is_rigid` Property Group
A simulated mass is placed at the end of the bone, which behaves like a rigid stick. This produces rotational motion only, with the pivot at the bone's base.

#### Properties
| Property | Description |
|----------|-------------|
| `length` | Distance from the base (in units) to the "tip" mass. Smaller values produce slow wobbling. Larger values produce finer motion. |
| `tip_mass` | How strongly gravity affects the "tip". A value of 0 disables gravity effects, while 1000 represents a large mass. |

#### Example
```
$jigglebone "Floppy" {
	is_rigid {
		tip_mass 100
		length 20
		angle_constraint 60 
	}
}
```
### The `is_flexible` Property Group
A simulated mass is placed at the end of the bone, which behaves like an elastic, flexible rod. This produces rotational motion only, with the pivot at the bone's base.

#### Properties
| Property | Description |
|----------|-------------|
| `yaw_stiffness` | Stiffness value for the local Yaw rotation axis |
| `yaw_damping` | Damping along the local Yaw rotation axis (min: 0, max: 10) |
| `pitch_stiffness` | Stiffness value for the local Pitch rotation axis |
| `pitch_damping` | Damping along the Pitch rotation axis (min: 0, max: 10) |
| `along_stiffness` | Stiffness along the oscillation axis. Used only when `allow_length_flex` is specified for this bone. |
| `along_damping` | Spring damping along the oscillation axis. Used only when `allow_length_flex` is specified for this bone (min: 0, max: 10). |
| `allow_length_flex` | By default, the bone retains its original length while oscillating. This parameter allows its length to change during oscillation. |
| `length` | Distance from the base in inches to the "tip" mass. Smaller values produce stronger oscillation. Larger values produce finer motion. |
| `tip_mass` | How strongly gravity affects the tip. Zero disables gravity effects, while 1000 represents a large mass. |

#### Example
```
$jigglebone "JigglyUpAndDown" {
	is_flexible {
		yaw_stiffness 100
		yaw_damping 3
		length 20
		yaw_constraint 0 0
	}
}
```

### The `has_base_spring` Property Group
A simulated mass is placed at the base of the bone. This produces translational motion only, moving the entire wobbling bone along the X, Y, and Z axes.

#### Properties
| Property | Description |
|----------|-------------|
| `stiffness` | Stiffness value |
| `damping` | Damping value |
| `left_constraint` | Maximum distance the bone can move along the local X axis |
| `left_friction` | Friction applied in the up/forward plane when the spring rubs against the left constraint (`left_constraint`) |
| `up_constraint` | Maximum distance the bone can move along the local Y axis |
| `up_friction` | Friction applied in the left/forward plane when the spring rubs against the up constraint (`up_constraint`) |
| `forward_constraint` | Maximum distance the bone can move along the local Z axis |
| `forward_friction` | Friction applied in the left/up plane when the spring rubs against the forward constraint (`forward_constraint`) |
| `base_mass` | How strongly gravity affects the oscillation |

#### Example
```
$jigglebone "Bouncy" {
	has_base_spring {
		stiffness 100 
		damping 1 
		left_constraint -20 20
		up_constraint -20 20
		forward_constraint -20 20
	}
}
```

### The `is_boing` Property Group
:::tip Tip
Documentation for this property group is not yet complete.
:::
Periodic compression and expansion of the bone scales the selected bone. It may cause the game to crash.

#### Properties
| Property | Description |
|----------|-------------|
| `stiffness` | ? |
| `damping` | ? |
| `left_constraint` | ? |
| `left_friction` | ? |
| `up_constraint` | ? |

### Angular Constraints
The parameters below can be used inside the `is_rigid` and `is_flexible` property groups. You can use all of them together or none of them.
Also note that each angular constraint requires nontrivial calculations, which could theoretically reduce FPS or increase CPU load.

| Name | Description |
|------|-------------|
| `angle_constraint` | Sets the maximum allowed angular deviation, creating a cone boundary that the wobbling bone cannot pass through |
| `yaw_constraint <min> <max>` | Sets the minimum and maximum allowed angular deviation along the local yaw rotation axis. Angles must not exceed +/- 90 degrees |
| `yaw_friction` | A nonzero value creates friction when the wobbling bone slides along the plane defined by the yaw limit. The value must not exceed 20 units |
| `pitch_constraint <min> <max>` | Sets the minimum and maximum allowed angular deviation along the local pitch rotation axis. Angles must not exceed +/- 90 degrees |
| `pitch_friction` | A nonzero value creates friction when the wobbling bone slides along the plane defined by the pitch limit. The value must not exceed 20 units |

#### Example
```
$jigglebone "Antlion.glasswingR_bone" {
	is_flexible {
		yaw_stiffness 700
		yaw_damping 6
		pitch_stiffness 700
		pitch_damping 8
		tip_mass 5
		length 30
		angle_constraint 37
	}
}

$jigglebone "JigglyUpAndDown" {
	is_flexible {
		yaw_stiffness 100
		yaw_damping 3
		length 20
		yaw_constraint 0 0
	}
}
```
