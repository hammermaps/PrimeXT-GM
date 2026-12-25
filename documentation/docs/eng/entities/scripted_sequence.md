# scripted_sequence, scripted_action, aiscripted_sequence

Move a monster to a place and let it play an animation (`scripted_sequence`) or attack, reload or jump (`scripted_action`). `aiscripted_sequence` is a `scripted_sequence` that takes the monster in any state.

## Properties

- **`Target`** - Entities to activate when the script is done, with **`Delay before trigger`** and **`KillTarget`**
- **`Target Monster`** - Name of the monster, otherwise its class, or `!activator`
- **`Action Animation`** - Animation of the script
- **`Idle Animation`** - Animation until the script is activated. A script that lets the monster walk or teleport shows it at the goal
- **`Move to Position`** - How the monster gets to the move target. *Instantaneous, when the script begins* moves it only when the monster really starts the script, *Instantaneous* already when the script takes over the monster
- **`Move target`** (`m_iszMoveTarget`) - Entity to go to instead of the script, also `!activator`
- **`Stop within this distance`** (`moveto_radius`) - The monster stops near the move target. Needed if the target is solid, like a player or a monster
- **`Turn target`** (`m_iszAttack`) - Entity to turn to or to attack: a name, `!activator` or a class within the search radius
- **`Turn mode`** (`m_fTurnType`) - *Match the angle of this script*, *Turn to the turn target*, *Don't turn*
- **`Search Radius`** - Distance for monsters given by their class, with **`Radius applies to`** also for names
- **`Search the monster by`** (`m_searchPolicy`) - Name, class or both
- **`Required state`**, **`Required follower state`** - The script waits for a monster in this state
- **`Priority`** - *Takes the monster from other scripts* ends another script of this monster
- **`Interrupted by`** (`m_interruptionPolicy`) - *Damage* (default), *Nothing* or only *Death*. With *Death*, using the monster or barnacles don't interrupt it either
- **`Damage during the script`** (`m_takeDamagePolicy`) - *None* makes the monster invulnerable, *Not lethal* leaves 1 health
- **`Fire when the monster is taken`** (`m_iszFireOnPossessed`), **`Fire On Begin Sequence`** (it is at its place), **`Fire when the action animation starts`** (`m_iszFireOnAnimStart`)
- **`Activator of the targets`** - Default is the script for these three and nobody for `Target`
- **`Repeat the action animation`** (`m_iRepeats`), **`Repeat from frame`** (0-255) - Plays the animation again
- **`Speed of the action animation`** (`m_playFramerate`) - 1 is normal
- **`Teleport after failed moves`** (`m_maxMoveFailAttempts`) - The monster is put at the goal after it couldn't get there so many times
- **`Delay before the first search`**, **`Delay between searches`** - In seconds, 1 by default
- **`AI Schedule when done`** - *Ambush* lets the monster wait for an enemy
- **`Master`** - The script doesn't start or search while it is locked
- **`Parent`**, **`Pitch Yaw Roll`** - Entity to attach to, and the angle

A script without a name starts by itself. It doesn't wait for a monster out of the search radius, it searches again.

## Spawnflags

- **`Repeatable`** (4) - The script can run more than once, otherwise it is removed
- **`Leave Corpse`** (8) - Leaves the corpse after a death animation instead of fading it out
- **`No Interruptions`** (32) - Same as *Interrupted by: Nothing*
- **`Override AI`** (64) - Takes the monster in any state, also in combat
- **`No Script Movement`** (128) - The monster is placed where the animation began when the script ends
- **`Fix anim. transitions`** (256) - Doesn't play an idle animation between two scripts
- **`Apply new angles`** (512) - Keeps the direction that the monster has at the end of the animation
- **`Search automatically`** (1024) - Starts by itself even with a name
- **`Search only once`** (4096) - Doesn't wait for a monster if there is none when the script is activated
- **`Don't reset the head`** (8192) - Allies keep looking at whom they talk to
- **`Loop the idle animation`** (16384) - For animations that don't loop
- **`Remove on interruption`** (32768) - Removes the script when it is interrupted
- **`Don't drop to floor`** (65536), **`Allow stuck`** (131072) - Leaves the monster where the animation ended
- **`Keep idle animation without a name`** (262144) - A script without a name plays the idle animation until it is interrupted
- **`Allow damage trigger condition`** (524288) - The trigger condition *Take Damage* of the monster works during the script
- **`Retry without a player nearby`** (1048576) - Otherwise a monster that finds no way waits until a player can see its place

## scripted_action

**`Action`** (`m_fAction`): *Ranged attack* (0), *Ranged attack 2* (1), *Melee attack* (2), *Melee attack 2* (3), *Special attack* (4), *Special attack 2* (5), *Reload* (6), *Jump* (7), *No action* (8).

The monster hits the turn target if **`Turn mode`** is *Turn to the turn target* and **`Move to Position`** is *No - Turn to Face* or a movement to another entity. Otherwise it attacks straight ahead.

- Human grunts and assassins throw or launch their grenade at the target (*Ranged attack 2*); assassins jump to it (*Jump*)
- Weapons, the beams of vortigaunts, bullsquids, alien grunts, controllers and the stomp of a gargantua aim at it
- The flames of a gargantua (*Melee attack 2*) last 4.5 seconds
- The mortar of the gonarch hits a target in any direction

A monster without the animation for an action does nothing.

Not supported yet: the coil attack of vortigaunts and the monsters of the Opposing Force.

See also [scripted_schedule and scripted_following](scripted_schedule.md) and [trigger_configure_monster](trigger_configure_monster.md).
