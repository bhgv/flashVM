# Camera.fps

[Русский](../ru/Camera.fps.md)

Read the requested frame rate. A device can negotiate or deliver a different actual rate.

## Syntax

```actionscript
fps:Number
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM exposes one host-granted camera per context in SWF 6–8. The SDL/V4L2 desktop player requires an explicit grant.

## Example

Grant a camera in the host. A missing grant makes Camera.get() return null.

```actionscript
var camera = Camera.get();
if (camera) { trace(camera.fps); }
```

## See also

[Camera](Camera.md) · [Camera.setMode](Camera.setMode.md) · [Camera.currentFps](Camera.currentFps.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_CAMERA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Camera.html#fps)
