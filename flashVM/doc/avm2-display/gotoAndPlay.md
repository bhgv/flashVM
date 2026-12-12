# MovieClip.gotoAndPlay

[Русский](gotoAndPlay.ru.md) · [Timeline](README.md#timeline)

```actionscript
gotoAndPlay(frame:Object, scene:String = null):void
```

Select a frame and resume automatic progression. Pass a one-based frame number or a frame label. A missing label, out-of-range number or named scene raises `ArgumentError` #2109. The selected frame's timeline operations run on the next display tick.

[Implementation](../../src/avm2/timeline.cpp#L261)
