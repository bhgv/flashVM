# Camera.index

[Русский](../ru/Camera.index.md)

Read the numerical slot identifying the granted camera. FlashVM exposes slot 0.

## Syntax

```actionscript
index:Number
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM exposes one host-granted camera per context in SWF 6–8. The SDL/V4L2 desktop player requires an explicit grant.

## Example

Grant a camera in the host. A missing grant makes Camera.get() return null.

```actionscript
var camera = Camera.get();
if (camera) { trace(camera.index); }
```

## See also

[Camera](Camera.md) · [Camera.names](Camera.names.md) · [Camera.get](Camera.get.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_CAMERA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Camera.html#index)
