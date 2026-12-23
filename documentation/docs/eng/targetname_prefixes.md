---
sidebar_position: 9
---

# Entity State Prefixes

This system was already present in the original implementation in the Spirit of Half-Life mod. Its purpose was to explicitly define the behavior of an activated target. This means objects with two or three stable states can be put into a specific state directly. A classic example is a func_door. If a door is in "toggle" mode, each subsequent activation either opens or closes it, depending on its current state. However, the mapper has no way to always activate the door to open it and, as a result, ignore an opening signal when the door is already open.

The prefix system is intended to fill this gap and greatly expand the mapper's options, while making scripts more stable and independent of player behavior. A player can block objects and disrupt scripts. The activation field for objects (usually called `Target`) can contain the following prefixes:

| Prefix | Description |
| :- | :- |
| `+` | Activate the target, turn it on |
| `-` | Deactivate the target, turn it off |
| `<` | Set a numeric parameter on the object using a postfix (the parameter depends on the object) |
| `>` | Reset the parameter set above, or perform a custom action (depends on the object) |
| `!` | Remove the object from the map |

The `+` and `-` parameters work the same way on all entities, except for objects that cannot be activated at all, such as worldspawn or player. The `!` parameter works similarly, removing objects from the map except those protected by the engine from accidental removal. These are players and worldspawn.

The `<` and `>` parameters, by contrast, are specific to each entity, because this implementation cannot configure every possible parameter on every object. Each entity therefore exposes only its highest-priority parameter, if it has one. For example, these prefixes let func_rotating change its rotation speed and direction, while for func_screenmovie they can start video playback at an arbitrary location, and so on.

More information about each prefix is provided in the documentation for the relevant entities. A numeric postfix usually supplements a prefix, but some logic entities can pass that numeric value to their targets unchanged, forwarding it without reacting to or modifying it. These behaviors are also described in the documentation for the specific objects.
