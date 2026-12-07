# MovieClip._rotate

[Русский](../ru/MovieClip._rotate.md)

Reads or sets the clockwise rotation of a MovieClip in degrees around its
registration point. It reads and changes the same transform as
[`MovieClip._rotation`](MovieClip._rotation.md).

## Syntax

```actionscript
clip._rotate:Number
```

| Value | Meaning |
|---|---|
| `clip` | MovieClip instance whose transform you want to inspect or edit. |
| `Number` | Angle in degrees. Fractional angles are supported. The getter returns the normalized angle in the interval −180° to 180°. |

Assigning an angle keeps the registration point in place. In the vector editor
the default point is the center of the figure's bounds. A saved custom center
becomes the registration point when the scene is exported to SWF.

## Availability

FlashVM 0.2025 and later, ActionScript 1 and 2. Runs in standalone FlashVM and
with DisVM. Use `_rotation` to run a SWF in classic Flash Player.

## Example

On a MovieClip frame, add a fifth of a degree to the current angle and print
the resulting value to Test Output.

```actionscript
this._rotate += 0.2;
trace(this._rotation);
```

[Set the center](../../VECTOR-EDITOR.md#edit-several-objects-and-their-appearance) ·
[MovieClip](MovieClip.md) ·
[Implementation](../../../flashVM/src/standard/movieclip_legacy_options.cpp)
