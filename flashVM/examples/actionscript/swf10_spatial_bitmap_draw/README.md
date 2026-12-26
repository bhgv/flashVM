# AS3 tutorial: draw a spatial MovieClip into BitmapData

[Русский](README.ru.md) · [Source](SpatialBitmapDrawTutorial.as) · [Spatial display rendering](../../../doc/AVM2_SPATIAL_RENDER.md)

## Build and run

Use the player-images profile (with ASC and declarations fetched as described by the [fixture runner](../../../tests/fixtures/avm2/swf10/run_asc_trace.py)). From the repository root:

```sh
cmake --build build-r04 --target flashvm_tests_avm2_timeline
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline \
  flashVM/examples/actionscript/swf10_spatial_bitmap_draw/SpatialBitmapDrawTutorial.as
```

## Walkthrough

1. Create a detached MovieClip source. Its x=200 is an eventual Stage placement, not a bitmap offset. Set an explicit camera centered at (0,0) with focal length 100 pixels.
2. Add a child at (20,20,100) and fill a 40×40 green rectangle. Its positive depth halves XY: the projected rectangle is (10,10)..(30,30).
3. Allocate an opaque 60×60 BitmapData cleared to dark blue. Pass a Matrix to draw; it shifts the projected coordinates by (5,8), so the image footprint is (15,18)..(35,38). The parent's location is not added.
4. Check an interior pixel (20,25) and an exterior pixel (45,25) with getPixel. The expected trace is `bitmap tutorial|true|true` in both engines. A false value indicates a geometry or drawing regression.
5. Present the bitmap on Stage by adding a Bitmap display object. It retains BitmapData; call dispose only when no consumer needs its pixels.

## API and implementation

| API | Purpose |
|---|---|
| [PerspectiveProjection](../../../doc/AVM2_TRANSFORM_PERSPECTIVEPROJECTION.md) | Set the local camera. |
| [DisplayObject.z](../../../doc/AVM2_DISPLAYOBJECT_Z.md) | Promote child into space. |
| [BitmapData.draw](../../../doc/BITMAP_DRAW.md) | Draw in the source-root basis rather than the Stage basis. |
| [Shared C ABI](../../../doc/FVM_SCENE3D_CLIP_SUBTREE_PROJECTION_STATE.md) | Snapshot subtree geometry for the common render path. |

This lesson illustrates the bounded SWF10 display-list implementation, not Stage3D; external mask groups, text, Scale9 and exact reference-player behavior require more work. For a singular source pose, hidden geometry and destination clipping, see the [regression fixture](../../../tests/fixtures/avm2/swf10/SpatialBitmapDrawMovie.as).
