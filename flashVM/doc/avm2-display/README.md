# AVM2 display and vector paths

[Русский](README.ru.md) · [Roadmap](../AVM2_ROADMAP.md)

The SWF 9 display list uses FlashVM's scene tree. `Sprite` and `MovieClip`
hold children, and `Shape` is a leaf. The `graphics` property of each
returns the same object on subsequent reads. Drawing commands append paths
to the native scene for rasterization at render time.

The APIs run in the AVM2 interpreter and JIT. Path coordinates are in local
pixels. FlashVM accepts finite inputs and resulting path points from
−1,000,000 to +1,000,000. Values outside this range raise `ArgumentError`
#2004. A wrong argument count raises `ArgumentError` #1063. Operations
complete synchronously in the movie context.

[Build the example and check pixels](../../tests/fixtures/avm2/README.md#build-graphics-tests) · [Example source](../../tests/fixtures/avm2/demo/GraphicsMovie.as)

### Object construction

[Shape](Shape.md) · [Sprite](Sprite.md) · [MovieClip](MovieClip.md) · [SimpleButton](SimpleButton.md) · [scale9Grid](scale9Grid.md)

### DisplayObjectContainer

[addChild](addChild.md) · [addChildAt](addChildAt.md) · [contains](contains.md) · [getChildAt](getChildAt.md) · [getChildByName](getChildByName.md) · [getChildIndex](getChildIndex.md) · [removeChild](removeChild.md) · [removeChildAt](removeChildAt.md) · [setChildIndex](setChildIndex.md) · [swapChildren](swapChildren.md) · [swapChildrenAt](swapChildrenAt.md)

Index 0 is the bottommost child. Script reordering keeps placement depths
available to the SWF timeline. ClipDepth masks follow their authored depth
intervals when shapes move in painter order. The order and transfer methods
run synchronously within one movie context and are available as bound AS3
functions. Loader manages its child list directly and rejects script
mutations with Error #2069.

### Timeline

[play](play.md) · [stop](stop.md) · [nextFrame](nextFrame.md) · [prevFrame](prevFrame.md) · [gotoAndPlay](gotoAndPlay.md) · [gotoAndStop](gotoAndStop.md) · [addFrameScript](addFrameScript.md) · [currentLabel](currentLabel.md)

[addEventListener](addEventListener.md) · [removeEventListener](removeEventListener.md) · [hasEventListener](hasEventListener.md)

On each active AVM2 tick, `Event.ENTER_FRAME` precedes placement and
constructors. `Event.FRAME_CONSTRUCTED` follows construction, then scripts
run for frames just entered, and `Event.EXIT_FRAME` ends the tick.
Live listeners receive all three events even outside the display tree on
the canonical movie tick. The events share `target` and `currentTarget` and
use `EventPhase.AT_TARGET`. Frame addresses
start at one and frame script indices start at zero. Named scenes, Stage and the dispatch phases
have a separate reference. [Build the test movies](../../tests/fixtures/avm2/README.md#building-the-timeline-tests)

[Scenes, Stage and events](../AVM2_SCENES_EVENTS.md)

### Graphics

[beginFill](beginFill.md) · [endFill](endFill.md) · [clear](clear.md) · [lineStyle](lineStyle.md) · [moveTo](moveTo.md) · [lineTo](lineTo.md) · [curveTo](curveTo.md) · [drawRect](drawRect.md) · [drawRoundRect](drawRoundRect.md) · [drawCircle](drawCircle.md) · [drawEllipse](drawEllipse.md)

[beginGradientFill](beginGradientFill.md) · [lineGradientStyle](lineGradientStyle.md)

### Bitmaps and geometry

[Bitmap, BitmapData and beginBitmapFill](../AVM2_BITMAP_TIMER.md#bitmapdata-and-bitmap) ·
[Point, Rectangle, transforms, bounds and hits](../AVM2_BITMAP_TIMER.md#geometry)

### Matrix

[Matrix](Matrix.md) · [createGradientBox](createGradientBox.md) · [createBox](createBox.md) · [clone](clone.md) · [concat](concat.md) · [identity](identity.md) · [rotate](rotate.md) · [scale](scale.md) · [translate](translate.md)
