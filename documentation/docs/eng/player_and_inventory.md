---
sidebar_position: 26
---

# Player and Inventory

These entities give the player things, take them away, and check what the player has. Names and keys are those of [Half-Life Featureful](https://github.com/FreeSlave/halflife-featureful). In multiplayer they affect the player who has triggered them.

## The inventory

The player can carry up to 16 kinds of things that the map invents: keys, batteries, documents. An item is only a name with a count. The optional file `templates/inventory.json` in the game folder describes them:

```json
{
    "items": {
        "battery_red": {
            "max_count": 5,
            "pickup_template": {
                "own_visual": { "model": "models/w_battery.mdl", "renderfx": "Glow Shell", "color": [255, 0, 0] },
                "soundscripts": { "Inventory.Pickup": { "waves": ["items/gunpickup4.wav"] } }
            }
        }
    },
    "special_items": {
        "item_adrenaline": { "max_count": 2 }
    }
}
```

| Name | Description |
| --- | --- |
| `max_count` | How many of it the player can carry. Without it, there is no limit. |
| `pickup_template` | How an `item_pickup` with this item looks and sounds: an object as in [Entity Templates](entity_templates.md), or the name of a template. |
| `special_items` | Limits for `item_antidote`, `item_radiation` and `item_adrenaline`. |

The console command `dump_inventory` prints the file and everything the player has. The items stay with the player over level changes and in saved games.

| Entity | Description |
| --- | --- |
| `item_pickup` | Gives `count` pieces of the item `item_name`. If the player can't take any of them, it stays. `noise` and `message` replace the sound and show a message. |
| `player_inventory` | Changes the count of `item_name`. `operation`: `1` adds, `-1` removes, `2` sets, `0` depends on the trigger type (On adds, Off removes, Set uses the value of the trigger). Without `item_name`, removing deletes the whole inventory. |
| `player_hasinventory` | Checks if the player has the item. |

`player_inventory` fires `on_count_change` when the count has changed, `on_max_count_limit` when the player has the most already, `on_count_overflow` when only a part fits, and `on_item_limit` when there is no room for another kind. The flag `Ignore the most` turns the limit off.

Which items are visible on the screen is described in [Hints, Message Boxes and the Journal](screen_texts.md#inventory-on-the-screen).

## The flashlight

The light of the flashlight wanders slightly in brightness and flickers for a moment about twice a minute. Below a quarter of the battery it gets darker and darker until it goes out. `r_flashlight_flicker` 0 to 2 sets the strength of the unrest and the flicker (1, kept in the configuration); the dimming of an empty battery stays. `r_flashlight_brightness` 0 to 4 sets the brightness (1). The beam has a bright middle and fades softly to the edge; `r_flashlight_texture 1` uses `gfx/flashlight` of the mod instead.

## Checks

`player_hasitem` (`item_type`: suit, flashlight, night vision, any light, long jump module), `player_hasweapon` (`weapon_name`, empty for any weapon) and `player_hasinventory` (`item_name`) fire `pass_target` or `fail_target`. They can also be the `master` of another entity.

`player_calc_ratio` delivers a value of the player to all keys that accept [values from entities](map_values.md): health, armor, ammo with or without the clips, count of an inventory item, or speed. With `value_notion` `1`, it is the fraction of the most possible.

## Changing the player

| Entity | Description |
| --- | --- |
| `game_player_settings` | Sets health, armor, suit, light, weapons and ammo, see below. |
| `player_capabilities` | Turns attack, jump, duck, use, step sounds, movement and saving on and off. For each: `-1` off, `1` on, `2` toggle, `3` depends on the trigger type. |
| `player_speed` | Sets the speed (`maxspeed`), as a fraction of the default or in units per second (`value_notion`). `0` is the default again. |
| `player_deployweapon` | The player takes `weapon_name` in the hands. |
| `player_hevsentence` | The suit says the sentence `message`, at once or in the queue. |
| `player_flicker` | Starts and stops flickering of the flashlight. |
| `player_stash` | Takes things from the player and gives them back when triggered again. For each kind: `0` leaves it, `1` takes it, `2` stores a copy. The things stay on their map. |
| `trigger_changemaxammo` | Sets how much of an ammo the player can carry (at most 254). |
| `trigger_changemaxclip` | Sets the size of the clip of a weapon that the player has (at most 127). `m_ExcessMode` decides about rounds that no longer fit. |

### game_player_settings

Without a name, it applies at the start of a single player game. With a name, it applies when triggered. Empty keys change nothing.

- `health`, `max_health`, `armorvalue`, `max_armor`, `antidotes`, `radcans` and `adrenalines` accept a sign in front of the number: `=` sets, `+` adds, `-` subtracts, `<` sets it only if the value is higher, `>` only if it is lower. A number without a sign sets the value if it is above zero.
- `allow_overheal` and `allow_overcharge` allow more than the most health and armor.
- `armor_strength` is the strength of the armor compared to health.
- Weapons: `-1` removes, `1` gives, `2` gives it again even if the player has it, so that its ammo is added.
- Ammo: a positive number adds, a negative one removes.

Health below 1 kills the player.

## Items

| Entity | Description |
| --- | --- |
| `item_antidote`, `item_radiation` | The suit uses them by itself against poison and radiation. After that, the player is safe from it for some seconds (skill values `antidote_time` and `antirad_time`). |
| `item_adrenaline` | Brings the player back to life after death with `adrenaline_health` health. For `adrenaline_duration` seconds, up to `adrenaline_deathsaves` further deaths are prevented. It doesn't help against falling and drowning. |
| `item_flashlight` | A flashlight that works without the suit. |
| `item_nvgs` | Night vision goggles. The flashlight key switches them if the player has no flashlight; they use the same battery. The picture is amplified and green with static, raster lines and short faults like on a tube display; It behaves like a real image intensifier: the view is soft, things beyond its range get flat and noisy, bright sources bloom and turn the amplification down. Console variables, kept in the configuration: `r_nightvision_noise` 0 to 2 strength of the static and the faults (1), `r_nightvision_range` in units (1200, about 30 m; 0 = no limit), `r_nightvision_tube` shows the round view of a tube (0 = off, the default, fills the screen; 1 = as high as the screen). No extra light falls into the world. |
| `item_shard`, `item_armorvest`, `item_helmet` | Armor. `health` sets the amount, also for `item_battery`. |
| `item_vial` | A little health. `health` sets the amount, also for `item_healthkit`. |

`item_shard` and `item_vial` need a model in the key `model` or in an [entity template](entity_templates.md).

### Random items

`item_random` creates one of up to 16 items. The keys are entity names, the values say how likely they are compared to each other:

```
"classname" "item_random"
"item_battery" "2"
"item_healthkit" "1"
"null" "1"
```

This gives a battery in half of the cases, and nothing in a quarter of them. Without a name, the item is there from the start, otherwise it appears when triggered. If many places use the same list, put it into one `info_item_random` and place `item_random_proxy` entities with its name in `template`.
