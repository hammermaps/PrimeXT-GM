---
sidebar_position: 27
---

# Hints, Message Boxes and the Journal

Entities send the name of a text, the text itself is in a file. This way a map can be translated without changing it. All files are optional; names and keys are those of [Half-Life Featureful](https://github.com/FreeSlave/halflife-featureful). They are read when a map is loaded.

## Texts

`messages.en.json` in the game folder contains the texts, `messages.json` and then `messages.<language>.json` (the language of the menu, cvar `ui_language`) replace single ones. Upper and lower case of the names does not matter. A long text can be in its own file:

```json
{
    "LAB_NOTE": "The door code is 1-4-7.",
    "LAB_LOG": { "file": "texts/lab_log.txt" }
}
```

A name that is not found is looked up in `titles.txt`, then it is shown as it is.

## env_hudhint

Shows for 5 seconds which key the player has bound to a command. `command` is the console command (`+use`, `+jump`, `impulse 100`), `message` the text. Without a text the usual name of the command is shown.

## game_messagebox

Shows `message` in a window. The mouse wheel and the page keys scroll it; use, attack and jump close it, as does the command `messagebox_close`.

- `distance`: the window opens only for a player who is not farther away, and closes when the player leaves (0: never).
- `position`: where the distance is measured from, an entity or `x y z`. Default is the entity itself.
- Flag 1: all players see it, otherwise only the one who has triggered it.

Up to 8 boxes can be open, the newest one is on top. Open boxes are kept in saved games.

## game_journal

Writes the text `message` into the section `netname` of the journal and replaces the old text there. An empty `message` clears the section. The entity is removed after use unless flag 1 is set; with flag 2 the player gets no notification.

In single player the journal is shown while the key of `+showscores` is held. Up to 8 sections are saved with the player. `journal.json` describes them, in the order in which they are shown:

```json
{
    "sections": {
        "objective": {
            "header": "OBJECTIVE_HEADER",
            "notification": "NEW_OBJECTIVE_LEFT",
            "notification_right": "NEW_OBJECTIVE_RIGHT",
            "sound": true
        },
        "inventory": { "header": "INVENTORY_HEADER", "show_inventory": true }
    }
}
```

| Key of a section | Meaning |
| --- | --- |
| `header` | Text above the section. |
| `notification`, `notification_right` | Text for a new record. If the right part is given, the name of the journal key is put between both. |
| `sound` | `true` for `misc/talk.wav`, or a sound file. |
| `show_inventory` | Also shows the icons of the inventory. The last section is placed at the bottom then. |
| `always_show` | Shows the section even when it is empty. |

The look of the journal and of the message boxes is set by these optional parts of the file. Sizes and positions are parts of the screen from 0 to 1, colors are `[255, 128, 0]`, `"255 128 0"` or `"#FF8000"`:

| Part | Keys |
| --- | --- |
| `geometry` | `width`, `height` (0.7), `padding_horizontal`, `padding_vertical` (0.05 of the window) |
| `notification_position` | `x` (1/18), `y` (0.2) |
| `render` | `text_color`, `notification_text_color`, `frame_color` (default: color of the HUD), `background_color` (black), `background_alpha` (160), `frame_alpha` (255), `background_additive`, `frame_additive` |

## Inventory on the screen

`sprites/hud_inventory.json` says which items of the [inventory](player_and_inventory.md) are visible. An item that is not listed, or whose sprite is missing in `sprites/hud.txt`, is not shown.

```json
{
    "sprite_alpha": 175,
    "text_alpha": 225,
    "items": {
        "battery_red": { "sprite": "item_battery", "position": "bottom", "color": [255, 0, 0] }
    }
}
```

| Key of an item | Meaning |
| --- | --- |
| `sprite` | Name in `sprites/hud.txt`. Default is the name of the item. |
| `color`, `alpha` | Default: color of the HUD, `sprite_alpha`. |
| `position` | `topleft` (or `status`), `topright`, `bottom`, or `hide` for only the journal. |
| `show_in_history` | Show the item like other pickups (on). |
| `show_in_journal` | Show the item in the journal (on). |
| `show_count_when_one` | Show the count also for a single item (off). |

`special_items` changes the same keys for `item_antidote`, `item_radiation` and `item_adrenaline`, which are shown without an entry too.

## Markers at usable objects

`templates/objecthint.json` puts sprites at entities: at the one that the use key would reach, and at all near ones that are worth finding. Without the file nothing is marked. The file is read on the server when a map is loaded.

```json
{
    "visuals": {
        "usable": { "sprite": "sprites/hud_brackets.spr", "color": [255, 200, 50] },
        "lock": { "sprite": "sprites/hud_brackets.spr", "color": [255, 50, 0] }
    },
    "templates": {
        "button": { "interaction": { "default": "usable", "unusable": null, "locked": "lock" } },
        "pickup": { "scan": { "default": "usable" }, "distance": 256 }
    },
    "entity_mapping": { "func_button": "button" },
    "pickup_mapping": { "battery_red": "pickup" },
    "category_mapping": { "ammo": "pickup", "weapon": "pickup" }
}
```

- `visuals`: `sprite`, `color` (default: color of the HUD) and `scale`. The size follows the entity.
- `templates`: `interaction` is the marker of the entity in reach of the use key, `scan` the one of all visible entities within `distance` in front of the player. Both have a `default`; `unusable` is shown when the entity is of no use at the moment (an empty charger, a pressed button, a medkit at full health), `locked` when its master is off. If one of the two is missing the default is used, `null` shows nothing. `vertical_offset` moves the marker.
- `entity_mapping`, `pickup_mapping` and `category_mapping` connect class names, names of inventory items (for `item_pickup`) and all ammunition or weapons with a template.

Every entity can also name its template itself with the key `objecthint`. An empty template (`"hidden": {}`) hides the marker of a single entity.

## Name and health of what you look at

The server setting `sp_allowmonsterinfo` (`mp_allowmonsterinfo` in multiplayer) is off by default:

| Value | Shown for |
| --- | --- |
| 0 | nothing |
| 1 | all monsters |
| 2 | allies |
| 3 | allies, while the medkit is in hand |

A `func_breakable` or `func_pushable` with the flag 32 shows its strength with every value.

The name comes from the key `displayname` of the entity, otherwise from the class name. `displaynames.json` in the game folder replaces names:

```json
{ "Security Guard": "Wachmann", "Zombie": "Zombie" }
```

The words `Health`, `Strength` and `Power Shield` can be replaced with the titles `__SHOWINFO_HEALTH`, `__SHOWINFO_STRENGTH` and `__SHOWINFO_POWERSHIELD` in `titles.txt`. The player switches the display off with `hud_showmonsterinfo 0`.
