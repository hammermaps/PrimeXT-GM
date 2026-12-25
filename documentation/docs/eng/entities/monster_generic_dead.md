<!-- generated from primext.fgd by scripts/fgd_docs.py, do not edit: write a page by hand instead -->

# monster_generic_dead

Dead body with any model (a point entity).

## Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `model` | studio | Model |  |
| `pose` | string | Pose. Name of an animation, its last frame is shown |  |
| `frags` | choices | Death type. Used without a pose: 36 = Just dead, 37 = Fell backwards, 38 = Fell forwards, 39 = Died violently, 66 = Head shot, 67 = Chest shot, 68 = Gut shot, 69 = Shot in the back | 36 |
| `body` | integer | Body | 0 |
| `skin` | integer | Skin | 0 |

## Common keys

It also has the keys of [DeadMonster](common_keys.md#deadmonster), [Reflection](common_keys.md#reflection), [Targetname](common_keys.md#targetname), [Appearflags](common_keys.md#appearflags), [RenderFields](common_keys.md#renderfields), [RenderFxChoices](common_keys.md#renderfxchoices), [Angles](common_keys.md#angles).
