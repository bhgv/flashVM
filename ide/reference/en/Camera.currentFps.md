# Camera.currentFps

[Русский](../ru/Camera.currentFps.md)

Read the recent delivered rate in frames per second. FlashVM uses up to 16 frames and reports zero before two timed deliveries, while muted or after a second of inactivity.

## Syntax

```actionscript
currentFps:Number
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM exposes one host-granted camera per context in SWF 6–8. The SDL/V4L2 desktop player requires an explicit grant.

## Example

Grant a camera in the host. A missing grant makes Camera.get() return null.

```actionscript
var camera = Camera.get();
if (camera) { trace(camera.currentFps); }
```

## See also

[Camera](Camera.md) · [Camera.fps](Camera.fps.md) · [Camera.muted](Camera.muted.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_CAMERA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Camera.html#currentFps)
