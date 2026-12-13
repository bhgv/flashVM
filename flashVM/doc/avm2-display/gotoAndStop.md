# MovieClip.gotoAndStop

[Русский](gotoAndStop.ru.md) · [Timeline](README.md#timeline)

```actionscript
gotoAndStop(frame:Object, scene:String = null):void
```

Select a frame and stop automatic progression. Pass a one-based number in the named or current scene or a label. An unknown address raises `ArgumentError` #2109. The selected frame changes immediately. Construction follows the current phase. [Frame navigation order](../AVM2_SCENES_EVENTS.md#frame-navigation-order)

[Reference](../AVM2_SCENES_EVENTS.md#scenes-and-labels) · [Implementation](../../src/avm2/timeline.cpp#L184)
