# MovieClip.gotoAndStop

Move the clip's playhead to a frame and keep that timeline stopped.

## Syntax

```actionscript
clip.gotoAndStop(frame);
```

## Parameters

frame · One-based frame number or a label on the same timeline.

## Result

The method changes the receiver's timeline and returns no value.

## Example

```actionscript
_root.gotoAndStop("outro");
```

## Availability

ActionScript 1 and 2 in FlashVM AVM1. The target label must exist in the clip.
