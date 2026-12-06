# MovieClip

A display object with a timeline and its own coordinate system. A clip can contain other clips, artwork and text.

## Create or attach

Use createEmptyMovieClip to create a named child at a depth, or attachMovie to place an exported symbol.

## Example

```actionscript
var drawing = _root.createEmptyMovieClip("drawing", 10);
drawing.moveTo(20, 20);
drawing.lineStyle(2, 0x224466);
drawing.lineTo(140, 80);
```

## See also

MovieClip.gotoAndStop · MovieClip.attachMovie · MovieClip.createEmptyMovieClip
