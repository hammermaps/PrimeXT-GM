---
sidebar_position: 7
---

# Debugging Systems

PrimeXT has various debugging systems designed to make life easier for the level designer. Usually, a mechanism is enabled through a console variable or command, though sometimes debugging is enabled for a specific entity with a special spawnflag (see the descriptions of new or modified standard entities).

Below are the console variables and commands, along with their purpose.

:::tip Tip
Do not use these commands and variables as part of gameplay — most of them will stop working in user mode.
:::

## Console Variables

| Name | Description |
| :- | :- |
| phys_debug | Enables visualization of collisions for the PhysX physics engine (requires the `-physxdebug` launch parameter) |
| phys_qdebug | Currently only draws the centers of **func_door_rotating**. |
| p_speeds | Displays information about the current state of the PhysX physics engine and objects in the scene. |
| r_speeds | Accepts values from 1 to 7. Displays various information about the renderer's state. |
| r_showtextures | Displays various loaded textures, grouping them by a specific property. Use the arrow keys to turn pages and ESC to exit the viewer. |
| sv_novis | Disables server-side entity culling by PVS, to distinguish it from client-side visibility culling. |
| r_novis | Disables client-side entity culling by PVS. Usually only affects world polygons, since entities are culled on the server. |
| r_nocull | Disables entity culling on the client, regardless of the culling type used. |
| r_lockpvs | Locks PVS updates so the level designer can see the view distance. |
| r_lightmap | A mode for visualizing lighting without the influence of albedo textures and normal mapping. |
| r_show_luminance | A mode for visualizing the luminance of the rendered scene. Together with r_lightmap, it also allows visualization of scene illuminance in photometric units. |
| r_scissor_glass_debug | Visualizes on screen the areas used to capture screenshots. Useful for finding the source of screenshots, as they are quite costly in terms of performance. |
| gl_wireframe | Enables visualization of polygon outlines |
| r_drawentities | The default value is **1**. Values from 2 to 7 draw bones, hitboxes, etc. |
| gl_renderer | The default value is **1**. Switching it to zero enables the game engine's renderer so you can compare the resulting image. This is probably not what you need. |
| showtriggers | Shows triggers on the map. Only works after restarting the level. |
| s_show | Displays information about sounds currently playing. |
| entity_show | Shows the entities around the player: **1** icons, **2** icons and names, **3** icons, names and boxes. See [Entity tools](#entity-tools). |
| entity_show_range | Range of **entity_show** in units, 1024 by default. |
| entity_show_filter | Limits **entity_show** to a class or name, for example `light*`. An empty string shows everything. |

## Console Commands

| Name | Description |
| :- | :- |
| edict_usage | Displays brief information about edicts. |
| entity_info | Displays detailed information about entities. |
| entpatch | Creates a dump of the entity description script file, which can be edited manually. The engine will then load that file instead of the built-in entities. |
| fire | Activates any entity under the player's crosshair, or activates an entity by explicitly specifying its name as a command argument. |
| impulse 103 | Displays information about the monster AI state. |
| impulse 104 | Displays information about global entities (whose state can be modified using **env_global**). |
| impulse 106 | Displays information about regular entities (name, global name, model, parent). |
| impulse 107 | Displays the texture name under the player's crosshair. |
| impulse 203 | Removes an object from the map (except the world and players, of course). |
| showtriggers_toggle | An alternative to the **showtriggers** cvar. Unlike it, this shows triggers without requiring a map restart. However, most modern compilers (ZHLT, VHLT) have an optimization that removes all triggers covered by the **AAATRIGGER** texture, leaving only the physics hull and no visible geometry. To avoid this, compile the map with the **`-nonullifytrigger`** command-line parameter for CSG, or use a differently named texture for triggers. |
| r_reloadshaders | Fully reloads and recompiles shaders in real time. |
| r_postfx_showmenu | Opens a menu for configuring the current post-processing effects preset (see the [env_postfx_controller](./entities/env_postfx_controller) entity) |

## Entity tools

These commands work in the server console and do not need `sv_cheats`. An entity is selected by its index, its **targetname** or its class; a trailing `*` matches the beginning of a name. `!aim` is the entity closest to the crosshair, which also finds point entities without a model.

| Name | Description |
| :- | :- |
| entity_list [name] | Without an argument: number of entities per class. With a name: index, class, name, target and position of every match. |
| entity_inspect [name] | Position, box, model, flags, render settings and state. Uses `!aim` without an argument. |
| entity_check | Searches for typical mistakes: targets that do not exist, parents that are not attached, models that are not loaded, brush models without volume, entities inside of walls. |
| entity_goto name [number] | Moves the player next to the entity and looks at it. The number selects one of several matches. |
| entity_fire name [toggle, on, off, set, reset] [value] | Uses the entity directly and prints its state before and after. |
| entity_set name key value | Sets a key like in the map editor. Many entities read their keys only while spawning. |
| entity_create class [key value]... | Creates an entity in front of the player. |
| entity_remove name | Removes entities, except the world and players. |
| dump_entities | Writes the state of all entities to `entities_<map>.txt` in the game directory, to compare two versions of a map. |

**entity_show** draws the editor icons from `sprites/fgd/` in the game: orange for triggers, red for monsters, blue for `func_*`, yellow for lights, green for the rest. It shows the 128 nearest entities, and only the first player (the host) sees them. The icon `sprites/fgd/<class>.spr` is used if it exists.
