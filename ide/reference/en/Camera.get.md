# Camera.get

[Русский](../ru/Camera.get.md)

Return the granted Camera object for this context. A missing grant or another index returns null.

## Syntax

```actionscript
get([index:Number]):Camera
```

## Parameters

- `index` — Optional device index. FlashVM has one granted slot at index 0. Omit the argument to select it.

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM exposes one host-granted camera per context in SWF 6–8. The SDL/V4L2 desktop player requires an explicit grant.

## Example

Grant a camera in the host. A missing grant makes Camera.get() return null.

```actionscript
var camera = Camera.get(0);
if (camera) { trace(camera.name); }
```

## See also

[Camera](Camera.md) · [Camera.names](Camera.names.md) · [Camera.index](Camera.index.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_CAMERA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Camera.html#get%28%29)
