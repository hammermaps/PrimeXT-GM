# scripted_sequence

Moves a monster entity to a specific location and/or plays a specified animation.

## Properties

- **`Name`** - Entity name
- **`Target`** - Name of the entity to activate
- **`Delay before trigger`** - Time before activation is triggered
- **`KillTarget`** - Name of the object to remove after activation
- **`Parent`** - Name of the entity to attach to
- **`Pitch Yaw Roll`** - Rotation angles
- **`Fire On Begin Sequence`** - Activates its target when the monster begins the sequence
- **`Target Monster`** - Name of the monster for this entity (the scripted_sequence itself)
- **`Action Animation`** - Name of the animation that *Target Monster* will perform
- **`Idle Animation`** - Idle animation
- **`Search Radius`** - Selects a monster within this radius to run the **scripted_sequence**
- **`Repeat Rate ms`** - How often to check whether a monster is within the search radius (in milliseconds)
- **`Move to Position`** - Sets how, or whether, the monster moves before performing the animation. *Instantaneous, when the script begins* moves it only when the monster really starts the script, *Instantaneous* already when the script takes over the monster

## Spawnflags

- **`Repeatable`** - If enabled, the sequence can run more than once. Otherwise, the entity is removed after the sequence ends
- **`Leave Corpse`** - Leaves the monster's corpse in the world after the sequence ends instead of fading it out
- **`Override AI`** - Allows the sequence to override the monster's current AI state
- **`No Script Movement`** - If enabled, the monster is placed where the action animation began when the sequence ends
- **`No Interruptions`** - Prevents the monster from interrupting the sequence
- **`Fix anim. transitions`** - Fixes animation transitions
