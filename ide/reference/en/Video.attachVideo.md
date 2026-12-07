# Video.attachVideo

[Русский](../ru/Video.attachVideo.md)

Display frames from a NetStream or a granted Camera. Passing null detaches the existing source and clears the surface.

## Syntax

```actionscript
attachVideo(source:Object):Void
```

## Parameters

- `source` — NetStream, Camera from the same context, or null.

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM uses its SWF display and decoder support in both players. Optional MEDIA codecs, camera grants and stream providers depend on the host.

## Example

Place a Video named screen on the timeline and grant a camera. Use a NetStream as source for file or RTMP playback.

```actionscript
var camera = Camera.get();
if (camera) { screen.attachVideo(camera); }
```

## See also

[Video](Video.md) · [Video.clear](Video.clear.md) · [Camera.get](Camera.get.md) · [NetStream.play](NetStream.play.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_VIDEO.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Video.html#attachVideo%28%29)
