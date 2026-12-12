# MovieClip.gotoAndStop

[Русский](gotoAndStop.ru.md) · [Timeline](README.md#timeline)

```actionscript
gotoAndStop(frame:Object, scene:String = null):void
```

Select a frame and stop automatic progression. Pass a one-based frame number or a frame label. A missing label, out-of-range number or named scene raises `ArgumentError` #2109. The selected frame's timeline operations run on the next display tick.

[Implementation](../../src/avm2/timeline.cpp#L261)
