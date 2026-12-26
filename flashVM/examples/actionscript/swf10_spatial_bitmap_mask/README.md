# AS3 tutorial: project a mask inside a BitmapData drawing source

[Русский](README.ru.md) · [Source](SpatialBitmapMaskTutorial.as) · [Spatial display rendering](../../../doc/AVM2_SPATIAL_RENDER.md) · [Basic draw tutorial](../swf10_spatial_bitmap_draw/README.md)

## Build and run

Use the player-images profile and ASC setup from the [fixture runner](../../../tests/fixtures/avm2/swf10/run_asc_trace.py). From the repository root:

```sh
cmake --build build-r04 --target flashvm_tests_avm2_timeline
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline \
  flashVM/examples/actionscript/swf10_spatial_bitmap_mask/SpatialBitmapMaskTutorial.as
```

## Walkthrough

1. Create a detached MovieClip source with local camera center (0,0) and focal length 100 pixels. Drawing takes place relative to this source, not Stage.
2. Place the green target at (20,20,100) and fill a 60×60 rectangle. Projection gives (10,10)..(40,40).
3. Place a separate white mask at (50,40,100). Its 50×20 rectangle projects to (25,20)..(50,30). Assign it as tile.mask rather than drawing it over the green tile. This creates a geometric intersection (25,20)..(40,30); the white paint is not visible.
4. Allocate an opaque bitmap with dark background and call draw. Check (30,25) inside the intersection, (15,25) outside the mask but inside the tile, and (45,25) in the stencil only. Expect `mask tutorial|true|true|true` in the interpreter and JIT. Failure means the geometry, mask composition or visibility rule changed.
5. The Bitmap display object retains its BitmapData; release or dispose the data only after the presentation no longer uses it. Set tile.mask to null to clear the association.

## Implementation and limits

- [BitmapData.draw](../../../doc/BITMAP_DRAW.md): draws into a transactional scratch bitmap and publishes the result.
- [PerspectiveProjection](../../../doc/AVM2_TRANSFORM_PERSPECTIVEPROJECTION.md): local camera.
- [Subtree projection](../../../doc/FVM_SCENE3D_CLIP_SUBTREE_PROJECTION_STATE.md): shared C API for prepared geometry.
- [Script mask rendering](../../../src/standard/movieclip_script_mask_render.inc): both target and mask use the common source-relative render path, without inverting the drawing root.
- [Regression](../../../tests/fixtures/avm2/swf10/SpatialBitmapMaskMovie.as): singular root, separate mask parent, source detachment and clearing.

The lesson covers geometric masks with both endpoints retained inside the drawing source. External masks still use the legacy mapping, and alpha coverage combined with script-mask groups is not supported. Full reference-player conformance, spatial text and Scale9 remain outside the check.
