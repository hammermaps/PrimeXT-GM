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
| `blood` | A color: `red`, `yellow`, `no`, `darkred`, `brightyellow`, `green`, `white`, `grey`, `brown`, `olive`, `greygreen`, `orange`, `goldish`, `peach`, `magenta`, `tan`, `blue`, `darkblue`, `bluish`. |
| `field_of_view` | `full`, `wide`, `average`, `tunnel`, `narrow` or the cosine of half of the angle (-1 to 1). |
| `visuals` | Other looks of the effects of the entity: name of the visual and an object or the name of another visual. |
| `soundscripts` | Other [sound scripts](sound_scripts.md): name of the script and an object or the name of another script. |
| `sound_replacement` | Other files for single sounds: `"scientist/sci_pain1.wav": "mymod/pain.wav"`. |
| `precached_sounds`, `precached_soundscripts` | Lists of sounds that the map triggers for this entity and that nothing else loads. |
| `speech_prefix` | Beginning of the names of the sentences of a talking monster, like the key "Speak as". |

The other properties of Half-Life Featureful (`children`, `skill`, `take_damage` and so on) are accepted, but they have no effect yet. The console names them when a map is loaded.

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
