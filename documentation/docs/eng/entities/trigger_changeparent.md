# trigger_changeparent

An entity for dynamically changing an entity's parent or detaching it from its current parent.

## Properties

- **`Name`**  - Entity name
- **`Target`** - Entity whose parent should be changed or removed
- **`Delay before trigger`** - Time in seconds before the object is activated
- **`KillTarget`** - Name of the object to destroy after activation
- **`New Parent (*locus)`** - Name of the new parent (leave empty to remove the current parent)

## Notes

- You can enter the keyword *locus in the **New Parent** field. The new parent of the entity specified in the target field will then be the entity that activated trigger_changeparent.
- Since most entities pass the activator pointer through unchanged, you can have an entity cross **trigger_multiple** or **trigger_once**, which activates trigger_changeparent, which then assigns the object specified in its target field to the entity that crossed the trigger. This makes it possible, for example, to build a crane with a magnet. This mode has many other uses as well.
