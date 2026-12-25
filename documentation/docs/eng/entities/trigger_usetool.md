# trigger_usetool

A zone in which a tool works. The tools are the weapons `weapon_camera`, `weapon_radio`, `weapon_blowtorch` and `weapon_tool`; outside of their zones they do nothing. While the player holds the tool inside its zone, an icon is shown on the left.

| Key | Meaning |
| --- | --- |
| `toolname` | the class name of the tool |
| `tooltarget` | a position (see [map values](../map_values.md)) the player has to look at |
| `target` | fired when the tool is used |
| `master` | the zone works only while the master is on |

Flag 1 removes the zone after the first use. The camera fires after 1.8 seconds and the player cannot walk while a tool is in use. The blowtorch also burns what is in front of it and fires its zone once a second.
