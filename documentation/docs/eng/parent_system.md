---
sidebar_position: 6
---

# Parent System

PrimeXT has a parent attachment system which, like its Half-Life 2 prototype, allows any number of objects to be attached to one another. It is primarily intended for kinematic objects such as doors, buttons, trains, elevators, and others. Its unique features include carrying a hierarchy across levels without losing functionality or breaking the system, as can happen in Half-Life 2, and forcibly attaching an object on the client (without accounting for physics). The latter lets the mapper attach various point entities — sprites, lights, laser beams, and, in specific cases, models — directly to NPC attachments.

The system also allows objects to be dynamically detached from a group (while preserving the hierarchy, of course) and attached to other arbitrary objects. To attach objects, use the special `parent` field and specify the parent's targetname. A dot followed immediately by a number tells the game to enable the client-side parent system; the number is the attachment index on the parent model.

The client-side parent system works only for studio models. This means only such models can act as parents, not brush models or sprites. To make it easier to port maps from the Spirit of Half-Life toolkit, the `parent` field has an alias, `movewith`, which does the same thing.

## System Limitations

- Not all objects can be linked correctly with this system. For example, attaching NPCs this way is not recommended, as it can cause interpolation problems and ultimately may not work as the level designer expects.
- Attaching the player is also unavailable, but you can attach objects to the player using trigger_changeparent by setting **New Parent** to either of the following:
  - The keyword `*locus`, provided trigger_changeparent was activated by a trigger_once, trigger_multiple, or trigger_inout that the player touched (i.e. the player was the activator)
  - The keyword `*player`
- You cannot enter `*player` directly in the parent field, because the player joins the server last, after all objects have already been linked together.
- Static lighting (precomputed by compilers) has no effect when objects are attached. You can use dynamic lighting instead; it will move with your objects.
- Some objects whose effects are client-side only will also fail to work correctly. These include env_bubbles, env_rain, env_static, env_funnel, and possibly func_mortar_field.
