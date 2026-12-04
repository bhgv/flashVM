# Work with an embedded Video

[Русский](AVM1_VIDEO.ru.md) · [SWF 1–8 compatibility](SWF8_ROADMAP.md) · [Play an FLV](AVM1_NET_STREAM.md) · [Video example](../../examples/firststeps/video/README.md)

In the SWF authoring tool, place an embedded video symbol on the timeline and
give the instance a name. The example uses `screen`. Put the script on a frame
that contains the instance. For a `Video` with no embedded packets, the object
can already be positioned and scaled.

```actionscript
screen.smoothing = true;
trace(screen.width + " x " + screen.height);
screen._width = 320;
screen.clear();
```

| Operation | Behavior |
| --- | --- |
| `new Video()` | Creates a script object with the current `Video.prototype`. Placing a video symbol creates a display object and initializes the video properties once on that prototype. |
| `width` and `height` | Read-only dimensions of the last decoded picture in pixels. An empty object reads zero on both axes. |
| `_width` and `_height` | Scaled stage bounds of the authored rectangle. They remain available on empty and cleared surfaces. |
| `smoothing` | Chooses interpolated or nearest-neighbor sampling. A write affects the current image and later frames of that instance. |
| `deblocking` | Accepts a mode from 0 to 7. FFmpeg uses mode 1 to disable its loop filter and its own codec defaults for the other modes. Lossless ScreenVideo blocks need no deblocking. |
| `attachVideo(source)` | Displays a NetStream or a Camera granted by the host. Pass null to detach. [Host camera](AVM1_CAMERA.md) |
| `clear()` | Removes the current image and keeps the last decoded size, playback position and transform. An updated authored picture becomes visible when playback advances. |

Embedded ScreenVideo v1 in SWF 7–8 uses the bundled zlib decoder in core and
MEDIA builds. Each packet decodes compressed BGR tiles and retains the previous
pixels for unchanged tiles. Sorenson Spark, VP6, VP6 with alpha and ScreenVideo
v2 use the optional MEDIA codecs when those decoders are present. Codec history
belongs to the placed instance and can be rebuilt after a seek or graph
transfer. The display snapshot retains the managed scene and pixels.

Other streaming formats and the complete Flash deblocking behavior
remain open. [Video class](../src/standard/video_class.cpp) · [Scene binding](../src/standard/movieclip_video.cpp) · [ScreenVideo decoder](../src/multimedia/video/screen_decode.cpp) · [Regression test](../tests/swf_video_class.cpp)
