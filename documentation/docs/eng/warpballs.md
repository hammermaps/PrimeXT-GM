---
sidebar_position: 25
---

# Teleport Effects

The optional file `templates/warpball.json` in the game folder describes teleport effects of monsters. The format is that of [Half-Life Featureful](https://github.com/FreeSlave/halflife-featureful).

```json
{
    "entity_mappings": {
        "auto": {
            "monster_headcrab": "small",
            "monster_gargantua": "huge",
            "default": "small"
        }
    },
    "templates": {
        "small": {
            "sprite1": { "sprite": "sprites/fexplo1.spr", "color": [77, 210, 130], "scale": 0.8, "framerate": 12 },
            "sound1": { "sound": "debris/beamstart2.wav", "volume": 1, "pitch": 100, "attenuation": 0.8 },
            "beam": { "sprite": "sprites/lgtning.spr", "color": [20, 243, 20], "width": 30, "noise": 65 },
            "beam_radius": 128,
            "beam_count": [8, 12]
        },
        "huge": { "inherits": "small", "beam_radius": 400, "spawn_delay": 0.5 }
    }
}
```

`templates` holds the effects. A list in `entity_mappings` chooses a template by the class of the monster, `default` is used for all others. Both kinds of names can be used in a map:

- `warpball` of [monstermaker](entities/monstermaker.md)
- `warpball_template` of [env_warpball_templated](entities/env_warpball_templated.md)

`dump_warpballs` prints the loaded templates. Mistakes in the file are printed with their line when a map starts.
