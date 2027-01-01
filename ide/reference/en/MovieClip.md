# MovieClip

[Русский](../ru/MovieClip.md)

MovieClip is a display container with its own coordinate system and timeline. It can hold symbols, drawings, bitmaps, text and other clips. Children of one parent paint in depth order, with higher numbers in front.

## Creation and depth

[Empty clip](MovieClip.createEmptyMovieClip.md) · [Library symbol](MovieClip.attachMovie.md) · [Duplicate a clip](MovieClip.duplicateMovieClip.md) · [Depth](MovieClip.getDepth.md) · [Topmost free depth](MovieClip.getNextHighestDepth.md) · [Text field](MovieClip.createTextField.md)

## Timeline

The current frame and playback state belong to the clip. Frame numbering starts at 1. External content is published after loading.

[Current frame](MovieClip._currentframe.md) · [Seek and stop](MovieClip.gotoAndStop.md) · [Seek and play](MovieClip.gotoAndPlay.md) · [Loaded content](MovieClip.getBytesTotal.md)

## Geometry and paint

Draw in local pixels. Stage coordinates include the translation, scale and rotation of the clip and its ancestors. In the diagram, the clip is translated by (30, 20) at unit scale. Its local point (10, 8) corresponds to stage point (40, 28).

![MovieClip local and stage coordinates](../images/movieclip-coordinates-en.svg)

[To stage coordinates](MovieClip.localToGlobal.md) · [To local coordinates](MovieClip.globalToLocal.md) · [Bounds](MovieClip.getBounds.md) · [Hit testing](MovieClip.hitTest.md) · [Fill](MovieClip.beginFill.md) · [Stroke](MovieClip.lineStyle.md) · [Mask](MovieClip.setMask.md) · [Thumbnail](MovieClip.snapshotBitmap.md)

## Example

Create a child, move it and draw a rectangle. The conversion writes the stage coordinates back into the same point object. Output shows `40, 28`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip._x = 30;
clip._y = 20;
clip.beginFill(3434393);
clip.moveTo(0, 0);
clip.lineTo(40, 0);
clip.lineTo(40, 20);
clip.lineTo(0, 20);
clip.endFill();
var point = [];
point.x = 10;
point.y = 8;
clip.localToGlobal(point);
trace(point.x + ", " + point.y);
```

## Availability

MovieClip is available in classic Flash and FlashVM AVM1. Individual articles give the versions and requirements for each operation. The methods run in standalone and DisVM-paired FlashVM.

[Authoring symbols](../../MOVIECLIP-AUTHORING.md) · [Flash method list](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html) · [Native registration](../../../flashVM/src/standard/movieclip_method_bindings.inc#L143)
