# trigger_dsp_zone

A brush trigger that changes the room sound (DSP effect) while the player is inside. On leaving, the effect that was active before returns. [trigger_sound](./trigger_sound) keeps its effect instead.

## Properties

- **`Name`** - Entity name
- **`Parent`** - Name of the entity this object will be attached to
- **`Room Type`** - Room type (sound simulation)

## Notes

- Do not let two zones overlap: the previous effect is stored when the player enters, so leaving them in another order restores the wrong one.
