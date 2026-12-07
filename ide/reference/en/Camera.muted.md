# Camera.muted

[Русский](../ru/Camera.muted.md)

Check whether live frames are currently unavailable. Active capture changes deliver Camera.Muted or Camera.Unmuted through onStatus.

## Syntax

```actionscript
muted:Boolean
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM exposes one host-granted camera per context in SWF 6–8. The SDL/V4L2 desktop player requires an explicit grant.

## Example

Grant a camera in the host. A missing grant makes Camera.get() return null.

```actionscript
var camera = Camera.get();
if (camera) { trace(camera.muted); }
```

## See also

[Camera](Camera.md) · [Camera.currentFps](Camera.currentFps.md) · [Video.clear](Video.clear.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_CAMERA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Camera.html#muted)
