# Camera.name

[Русский](../ru/Camera.name.md)

Read the label supplied by the host for the selected camera.

## Syntax

```actionscript
name:String
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM exposes one host-granted camera per context in SWF 6–8. The SDL/V4L2 desktop player requires an explicit grant.

## Example

Grant a camera in the host. A missing grant makes Camera.get() return null.

```actionscript
var camera = Camera.get();
if (camera) { trace(camera.name); }
```

## See also

[Camera](Camera.md) · [Camera.names](Camera.names.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_CAMERA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Camera.html#name)
