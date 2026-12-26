---
sidebar_position: 23
---

# Entity Templates

The optional file `templates/entities.json` in the game folder changes models, sounds, health and more of entities without new code. Format and names are those of [Half-Life Featureful](https://github.com/FreeSlave/halflife-featureful).

```json
{
    // all headcrabs of the game
    "monster_headcrab": {
        "health": [10, 20, 30],
        "soundscripts": {
            "HeadCrab.Idle": { "waves": ["mymod/crab_idle.wav"], "pitch": 120 }
        }
    },
    // only entities with the key "ent_template" set to "female_scientist"
    "female_scientist": {
        "own_visual": { "model": "models/mymod/scientist_f.mdl" },
        "speech_prefix": "FEM"
    }
}
```

A template has the name of an entity class, or a free name that the key `ent_template` (Template) of an entity uses. If an entity has the key, the template of its class is not used. For a `monstermaker`, the key applies to the monsters it creates. Projectiles use the template of the entity that has launched them, unless they have an own one.

Values that the map sets for an entity (model, health, render mode, class) always win.

## Properties

| Name | Description |
| --- | --- |
| `inherits` | Name of another template. Everything this template doesn't set comes from there. |
| `own_visual` | Look of the entity: an object as in [Visuals](visuals.md), or the name of a visual. |
| `gib_visual` | Look of the pieces when the monster gets gibbed. |
| `classify` | Class for the [relations of the monsters](npc_classes.md), for example `"Player Ally"`. |
| `health` | A number, a range `{ "min": 50, "max": 70 }`, a list of three values for easy, medium and hard, or the name of a skill value such as `"zombie_health"`. |
| `size` | `{ "mins": [-16, -16, 0], "maxs": [16, 16, 72] }` or one of `snark`, `headcrab`, `small`, `human`, `large`, `item`, `small_item`, `sodacan`. |
| `blood` | A color: `red`, `yellow`, `no`, `darkred`, `brightyellow`, `green`, `white`, `grey`, `brown`, `olive`, `greygreen`, `orange`, `goldish`, `peach`, `magenta`, `tan`, `blue`, `darkblue`, `bluish`. As an object `{ "color": "yellow", "by_hitgroup": [ { "hitgroup": "head", "color": "green" } ] }` hits of single hit groups bleed differently. |
| `field_of_view` | `full`, `wide`, `average`, `tunnel`, `narrow` or the cosine of half of the angle (-1 to 1). |
| `visuals` | Other looks of the effects of the entity: name of the visual and an object or the name of another visual. |
| `soundscripts` | Other [sound scripts](sound_scripts.md): name of the script and an object or the name of another script. |
| `sound_replacement` | Other files for single sounds: `"scientist/sci_pain1.wav": "mymod/pain.wav"`. |
| `precached_sounds`, `precached_soundscripts` | Lists of sounds that the map triggers for this entity and that nothing else loads. |
| `speech_prefix` | Beginning of the names of the sentences of a talking monster, like the key "Speak as". |

## Melee attacks

`trace_hull_attacks` changes single attacks of a monster. The names are the numbers of the animation events of the model that perform the attacks (for `monster_zombie` 1, 2 and 3). What an entry doesn't set stays as the monster does it.

```json
"monster_zombie": { "trace_hull_attacks": {
	"1": { "distance": 90, "damage_info": { "damage": "*2" }, "knock": { "up": 200 } }
} }
```

| Property | Content |
|---|---|
| `distance` | reach of the attack |
| `height` | height the attack starts at, a number or `"*0.75"` of the height of the monster |
| `damage_info` | `damage` (written like a value of `skill`), `type` (a damage type or a list) and `type_policy`: `add` (default) or `replace` |
| `punchangle` | kick of the view of the one that was hit: `pitch`, `yaw`, `roll` |
| `knock` | speed it gets: `forward`, `right`, `up`, with `player_only` only players |

This works for attacks of the monsters that use the usual test (not the kicks and swipes of the gargantuas). The sounds of the attacks are changed with `soundscripts`.

## When a monster attacks

`check_melee_attack1` and `check_melee_attack2`, for example `{ "distance": 100, "dot": 0.5 }`: the monster uses its first or second melee attack when the enemy is at most this far away and this far in front (cosine of the angle). The property replaces the own test of the monster; a value that is left out is 64 or 0.7.

`leap_attack` changes the jump of `monster_headcrab` (also the babies and the shock roach) and `monster_panthereye` at their enemy:

| Property | Content |
|---|---|
| `damage_info` | `damage` of the hit |
| `punchangle` | kick of the view of a player: `pitch`, `yaw`, `roll` |
| `max_jump_speed` | fastest jump, a smaller value makes it shorter |
| `max_jump_height` | highest point of the arc above the monster |

## Gibs

`gib_disposition` lists the pieces a gibbed monster leaves behind, in place of the usual ones. A model of the map (key `gibmodel`) comes first.

```json
"monster_zombie": { "gib_disposition": [
	{ "count": 1, "position": "head" },
	{ "count": 6, "min_body": 1, "max_body": 5, "fly_away": "random" }
] }
```

| Property | Content |
|---|---|
| `count` | number of pieces (1) |
| `body`, `min_body`, `max_body` | part of the model, without it the usual ones |
| `visual` | other model or look, without it `gib_visual` or the usual model |
| `position` | `box` (anywhere in the monster, default) or `head` |
| `fly_away` | `directed` (away from the hit, default) or `random` |
| `throw_at_player_chance` | 0 to 1 |
| `blood` | color of the piece, without it that of the monster |

## Senses, squads and body

| Property | Content |
|---|---|
| `soundmask` | What the monster hears: a list of `combat`, `world`, `player`, `carrion`, `meat`, `danger`, `garbage`, or `{ "sounds": [ ... ], "op": "add" }` with `replace` (default), `add` or `remove`. The key `soundmask` of the map comes first. |
| `squad_capability` | `true` or `false` (can form a squad), or an object with `can_recruit`, `deny_recruiting` (nobody takes it), `allow_different_classification`, `require_same_classname` and `require_same_ent_template`. |
| `open_door_capability` | Whether the monster can open doors. |
| `collision_box` | `{ "mins": [...], "maxs": [...] }`: the box around the entity that triggers and hit tests start with, apart from the size used for moving (`size`). |
| `size_for_grapple` | What the barnacle grapple does with it: `no`, `small` (pulled to the player), `medium`, `large` or `fixed` (the player is pulled). |
| `displayname` | Name shown when the player looks at it; the key `displayname` of the map comes first. |

## Children

`children` changes what an entity creates: the soldiers of an osprey, the headcrabs of the big momma, the shock roach a shock trooper drops and the shock troopers of the gene worm. It is one object or a list of them. With a list, one entry is chosen for each child; `chance` (default 1) sets how often.

```json
"osprey_mixed": {
	"children": [
		{ "classname": "monster_human_grunt" },
		{ "classname": "monster_robogrunt" },
		{ "parameters": { "weapons": 10 }, "chance": 0.5 }
	]
}
```

Without `classname` the entity creates what it always creates. `parameters` are keys as a map would set them.

## Skill values

`skill` gives the entity its own values instead of those of `skill.cfg`. The names are those of the console variables without `sk_` and without the number of the skill level, for example `islave_health` or `zombie_dmg_one_slash`. A value is a number, a range (`[10, 20]`), three of these for easy, medium and hard, `"*1.5"` (factor of the normal value) or the name of another skill value. It also applies to what the entity shoots, as far as that reads skill values of monsters; damage of the player's weapons is not changed.

## Damage

`take_damage` is a list of rules. The first rule whose conditions apply changes the damage; without such a rule the damage stays.

```json
"only_bolts": {
	"take_damage": [
		{
			"conditions": { "inflictor": { "classname": "crossbow_bolt", "negate": true } },
			"modifier": { "skip_damage": true }
		}
	]
}
```

| Condition | Applies if |
| --- | --- |
| `dmg_type` | the damage has one of these types (`"bullet"`, `"blast"`, a list …); with `"dmg_type_match": "all"` all of them |
| `dmg` | the amount is `"<10"`, `"<=10"`, `">10"` or `">=10"` |
| `inflictor`, `attacker`, `self` | the class is `classname` (a name or a list, `"same"`: the class of the entity itself); `negate` turns it around |
| `attack_affinity` | list of `enemy`, `friendly`, `neutral`, `self`: how the attacker and the entity stand to each other |

| Modifier | Effect |
| --- | --- |
| `dmg` | `"=5"` sets, `"*0.5"` multiplies, `"+5"` and `"-5"` add and subtract; `health` as number means the health of the victim |
| `dmg_min_threshold` | a rule doesn't reduce the damage below this |
| `skip_damage` | no damage at all |
| `gib` | `always` or `never`: what happens to the body if this hit kills |

The rules apply to monsters and players. Blood and other effects of a hit still appear. `attack_affinity`, `no_blood` and `gib` of Half-Life Featureful are not available yet; a rule that uses them is reported and left out.

## Hits

`trace_attack` rules act on single hits, before the factor of the hit group is applied. Only monsters have them. **If a template has such rules, they replace what the monster does on its own**, for example the helmet of the grunt or the armor of the gargantua. The first rule whose conditions apply is used.

```json
"helmet": {
	"trace_attack": [
		{
			"conditions": { "dmg_type": ["bullet", "club"], "hitgroup": 11 },
			"modifier": { "dmg": "-20", "dmg_min_threshold": 0.01, "hitgroup": "head" },
			"threshold_effects": { "ricochet": { "chance": 1.0, "scale": 1 } }
		},
		{ "conditions": { "hitgroup": 11 }, "modifier": { "hitgroup": "head" } }
	]
}
```

Conditions and modifiers are those of `take_damage`, plus:

| Name | Description |
| --- | --- |
| `conditions.hitgroup` | a hit group or a list: number or `generic`, `head`, `chest`, `stomach`, `left_arm`, `right_arm`, `left_leg`, `right_leg` |
| `conditions.invert_hitgroup_check` | all other hit groups |
| `conditions.self.body` | `{ "bodygroup": 1, "submodel": 0 }`: the part of the model the monster has right now |
| `modifier.hitgroup` | counts the hit for this group |
| `modifier.no_blood` | the hit shows no blood (only in `trace_attack`) |
| `effects` | what a hit shows: `ricochet` (`chance`, `scale`, `certain_on_new_frame`) and `tracer` (`chance`, `variance`, `certain_on_new_frame`) |
| `threshold_effects` | the same, shown if `dmg_min_threshold` was reached |

`certain_on_new_frame` shows the effect for the first hit of a frame whatever the chance is. `inflictor` is the attacker here, the game doesn't pass the projectile of a hit.

## Power shield

`power_shield` gives a monster a second health. It takes the hits until it is used up and charges again from a reserve. Only monsters have it.

```json
"shielded": {
	"power_shield": {
		"armor": 40,
		"absorption": 1.0,
		"reserve": 100,
		"recharge": { "delay_after_hurt": 3, "interval": 0.5, "armor_per_update": 5 },
		"take_damage": [ { "conditions": { "dmg_type": "shock" }, "dmg_factor": 3 } ]
	}
}
```

| Name | Description |
| --- | --- |
| `armor` | strength of the shield: a value written like one of `skill`; `"*2"` is twice the health |
| `absorption` | share of a hit the shield takes, 0 to 1 (1) |
| `reserve` | all that can be charged again; without it the shield never comes back |
| `recharge` | seconds without a hit before it charges (`delay_after_hurt`, 3), seconds between two steps (`interval`, 0.5) and the step (`armor_per_update`, 5) |
| `take_damage` | what a hit costs the shield: `conditions` as in `take_damage` above and `dmg_factor`; the first rule that applies is used |
| `render_shield` | the monster glows when it is hit, visual `PowerShield.Render` (true) |
| `render_impact_debris` | sprite at the place of the hit, visual `PowerShield.Debris` (true) |

With `absorption` 1 a hit on the shield shows no blood. `render_impact_particles` is read and has no effect. Turrets use the shield but don't charge it. The debug command `entity_inspect` shows the shield as `armor=now/full`.

## Cloaking

`cloaking` lets a monster fade out and in.

```json
"stalker": {
	"cloaking": { "ability": 1, "opacity": 20, "cloak_speed": 50, "uncloak_when": ["moving", "has_no_enemy", "hopping"] }
}
```

| Name | Description |
| --- | --- |
| `ability` | 0 or missing: no cloaking; a value written like one of `skill`, so it can differ between the skill levels |
| `opacity` | render amount when cloaked, 0 to 255 (20) |
| `cloak_speed`, `uncloak_speed` | change of the render amount per think, ten per second (50; `uncloak_speed` as `cloak_speed`) |
| `uncloak_when` | the monster is cloaked unless one of these applies (default `moving`, `has_no_enemy`, `hopping`) |
| `cloak_when` | instead: cloaked only while one of these applies |

Conditions: `moving`, `standing`, `attacking`, `reloading`, `not_on_ground`, `on_ground`, `has_no_enemy`, `has_enemy`, `taking_damage`, `hopping`. A dead monster is visible. The sound script `Cloaking.Start` is played when it disappears; it has no sound unless a map or template gives it one. Don't use it on `monster_human_assassin`, which cloaks on its own.

## Pain sounds

`pain` limits how often a monster cries out when it is hurt. It comes on top of what the monster does itself (many wait or roll a die already), so it can make a monster quieter, not louder.

```json
"tough": { "pain": { "delay": [2, 4], "chance": 0.5, "lower_bound_dmg": 10 } }
```

| Name | Description |
| --- | --- |
| `delay` | seconds until the next cry: a number, `[min, max]` or `{ "min": 2, "max": 4 }` |
| `chance` | 0 to 1 |
| `lower_bound_dmg` | cries only for more damage than this |
| `allow_when_dying` | accepted; the calls of the game check for this themselves |

## Regeneration

`passive_regeneration` gives a monster health back while it goes on with what it does. With `active_regeneration` it stops to recover.

```json
"healing": {
	"passive_regeneration": { "health_per_update": 2, "interval": 0.5, "delay_after_hurt": 5, "health_fraction_limit": 0.8 }
},
"healer": {
	"regeneration_resource": { "amount": 100 },
	"active_regeneration": {
		"health_per_update": 5,
		"resource_type": "standard",
		"sequence": "eatbodystand",
		"health_fraction_combat_trigger": 0.5,
		"particles_per_update": 5
	}
}
```

Both:

| Name | Description |
| --- | --- |
| `health_per_update` | health for each step, without it nothing happens |
| `interval` | seconds between two steps (default 0.5, at least 0.1) |
| `health_fraction_limit` | stops at this part of the full health (default 1) |
| `resource_type` | what the healed health is taken from, without it healing costs nothing: `"standard"` is `regeneration_resource`, `"native"` the monster's own store (energy of `monster_alien_slave`, medicine of `monster_human_medic_ally`, none for other monsters). Both as a list are used in that order |
| `play_sprite` | sprite at the body for each step, visual `PassiveRegen.Sprite` or `ActiveRegen.Sprite` |
| `particles_per_update` | number of glowing dots for each step (`...Regen.Particle`); they rise for the `life` of the visual and then fade out |
| `particles_fade_time` | seconds they take to fade out (default 0.5) |
| `beams_per_update` | number of rising beams for each step (`...Regen.Beam`) |

The sound scripts `PassiveRegen.Update` and `ActiveRegen.Update` are played with each step, they have no sound unless a map or template gives them one.

Passive only:

| Name | Description |
| --- | --- |
| `delay_after_hurt` | seconds without damage before it starts (default 5) |

Active only:

| Name | Description |
| --- | --- |
| `health_fraction_combat_trigger`, `health_fraction_noncombat_trigger` | starts when the health is at or below this part, in a fight (0.6) and otherwise (1) |
| `cooldown` | seconds before it can start again (default 5) |
| `sequence` | animation of the model to play; one run of it is one regeneration. Without it, or if the model lacks it, the monster stands still |
| `early_finish` | ends as soon as nothing is left to heal (default false) |

The monster starts it when it picks its next action, not in the middle of one. Heavy damage or a dangerous sound ends it. Monsters without their own think, such as turrets and helicopters, don't regenerate.

`regeneration_resource` is `{ "amount": ... }`, a value written like one of `skill`.

## Drops

`loot_drop` is what falls out of a monster when it is killed. `equipment_drop` falls instead of the weapon the monster would drop on its own; `[]` means it drops nothing.

```json
"supplier": {
	"loot_drop": {
		"items": [ "item_battery", { "classname": "item_healthkit", "chance": 0.5, "weight": 2 }, "ammo_357" ],
		"max_weight": 3
	}
},
"officer": {
	"equipment_drop": [
		{ "classname": "weapon_357", "weapons": 1 },
		{ "classname": "item_security", "at_position": "body" }
	]
}
```

`loot_drop` is a list of items or an object with `items` and `max_weight`. An item is a class name or:

| Name | Description |
| --- | --- |
| `classname` | entity that is created |
| `ent_template` | name of a template for it |
| `pickup_name` | name of an `item_pickup` |
| `chance` | 0 to 1 (1) |
| `weight` | with `max_weight`: how much of it the item uses up (1) |

With `max_weight` the items are tried in random order until the weight is used up; the first one may be heavier.

An entry of `equipment_drop` has `classname` and `ent_template` as above, and:

| Name | Description |
| --- | --- |
| `weapons` | only for monsters with these bits in their key `weapons` |
| `weapons_match` | `one` of the bits (default), `all`, `none` or `exact` |
| `at_position` | `gun`: where the monster holds its weapon (default); `body`: at its middle |

The list falls where the monster would let go of its weapon; a monster without one drops it when it has died or is gibbed. A template for an item written directly into the list, as in Half-Life Featureful, is not supported: give it a name.

The remaining properties of Half-Life Featureful are accepted, but they have no effect yet. The console names them when a map is loaded.

## Errors

A wrong value is ignored, the rest of the file is used. The host of the game sees a notice, the console shows the reason. `dump_templates` lists all templates.

## Behaviour after a failed chase

```json
"wandering_zombie": { "npc_behavior": { "chase_enemy_failed": "wander" } }
```

What a monster does that finds no way to its enemy:

| Value | Behaviour |
| --- | --- |
| `fail` | waits a moment |
| `retreat` | takes cover from the enemy |
| `wander` | walks to another node and tries again from there |
| `retreat_or_wander` | wanders if the enemy is hidden, otherwise takes cover |

Without it each class does what it does by default, none of them wanders.
