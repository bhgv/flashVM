# Camera

[Русский](../ru/Camera.md)

Discover the camera made available to this movie and use it as a Video source. Capture permission belongs to the host.

## Syntax

```actionscript
Camera
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM exposes one host-granted camera per context in SWF 6–8. The SDL/V4L2 desktop player requires an explicit grant.

## Example

Place a Video named screen on the timeline and grant a camera to the player.

```actionscript
var camera = Camera.get();
if (camera) { screen.attachVideo(camera); }
```

## See also

[Camera.get](Camera.get.md) · [Camera.names](Camera.names.md) · [Camera.setMode](Camera.setMode.md) · [Video.attachVideo](Video.attachVideo.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_CAMERA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Camera.html)
