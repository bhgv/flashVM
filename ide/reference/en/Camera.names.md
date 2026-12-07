# Camera.names

[Русский](../ru/Camera.names.md)

Read an array containing the explicitly granted device label. The array is empty until a host grants a camera.

## Syntax

```actionscript
names:Array
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM exposes one host-granted camera per context in SWF 6–8. The SDL/V4L2 desktop player requires an explicit grant.

## Example

Grant a camera in the host. A missing grant makes Camera.get() return null.

```actionscript
var names = Camera.names;
trace(names.length);
```

## See also

[Camera](Camera.md) · [Camera.get](Camera.get.md) · [Camera.name](Camera.name.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_CAMERA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Camera.html#names)
