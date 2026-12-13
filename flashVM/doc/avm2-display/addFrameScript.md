# MovieClip.addFrameScript

[Русский](addFrameScript.ru.md) · [Timeline](README.md#timeline)

```actionscript
addFrameScript(...pairs):void
```

Pass pairs of a zero-based frame index and a `Function`. A new pair replaces the registered script for the frame. Use `null` to remove it. FlashVM validates all pairs before it applies them. An unmatched argument raises `ArgumentError` #1063, and an out-of-range index raises #2109. The clip retains callbacks until replacement, removal or collection. When the clip enters that frame, the callback runs after `FRAME_CONSTRUCTED` and before `EXIT_FRAME`.

[Implementation](../../src/avm2/timeline.cpp#L115)
