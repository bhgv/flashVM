# MovieClip.setMask

[Русский](../ru/MovieClip.setMask.md)

Clip the visible and interactive portion of a MovieClip to a mask.

## Syntax

```actionscript
clip.setMask(mask:Object):Void
```

## Contract

Pass a live mask clip or a path to it. Its fills supply vector coverage. Under the SWF 8 bitmap-cache policy the rendered alpha can supply the coverage instead. Pass null to detach the mask. A masked clip and source must share one FlashVM context.

## Availability

Flash Player 6–8 · FlashVM vector and SWF 8 raster modes

## Example

```actionscript
artwork.setMask(windowShape);
// Invoke to restore the complete artwork.
artwork.setMask(null);
```

[Provider guide](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md)
