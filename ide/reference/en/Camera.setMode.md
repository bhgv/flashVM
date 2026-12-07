# Camera.setMode

[Русский](../ru/Camera.setMode.md)

Request a different capture size and frame rate on the existing device. The host negotiates and applies the change between script callbacks.

## Syntax

```actionscript
setMode([width:Number], [height:Number], [fps:Number], [favorArea:Boolean]):Void
```

## Parameters

- `width` — Requested width in pixels, default 160.
- `height` — Requested height in pixels, default 120.
- `fps` — Requested rate in frames per second, default 15.
- `favorArea` — True favors frame dimensions. False can prioritize frame rate where the driver reports discrete choices. Default true.

## Result and behavior

This is a request. Read width, height and currentFps after more frames arrive to inspect delivery.

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM exposes one host-granted camera per context in SWF 6–8. The SDL/V4L2 desktop player requires an explicit grant.

## Example

Grant a camera in the host. A missing grant makes Camera.get() return null.

```actionscript
var camera = Camera.get();
if (camera) { camera.setMode(320, 240, 15, true); }
```

## See also

[Camera](Camera.md) · [Camera.width](Camera.width.md) · [Camera.height](Camera.height.md) · [Camera.currentFps](Camera.currentFps.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_CAMERA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Camera.html#setMode%28%29)
