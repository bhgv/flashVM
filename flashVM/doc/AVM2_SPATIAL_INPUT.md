# AS3: spatial pointer input

[Русский](AVM2_SPATIAL_INPUT.ru.md) · [AS3 tutorial](../examples/actionscript/swf10_spatial_input/README.md)

Traversal picks interactive targets front to back. Preserves mouseEnabled, mouseChildren, hitArea, visibility and getObjectsUnderPoint origin checks. For spatial ancestry, own paths and masks are tested in their own planes; the ancestor viewport restricts children even without a timeline sibling mask. Flat chains retain affine geometry.

| API | Behavior |
|---|---|
| MouseEvent.localX / localY | Original target-local pixels, ray with camera; NaN for unavailable intersection. |
| MouseEvent.stageX / stageY | Original host event point in logical Stage pixels. |
| DisplayObject.mouseX / mouseY | For SWF10+, spatial pointer coordinates in the local plane; former path for 2D and older versions. |
| getObjectsUnderPoint | Search accessible painted descendants using the same geometry. |
| hitArea, mask, scrollRect | Input regions and masks are tested in their own planes. |

[Target traversal](../src/avm2/input_target.cpp#L107) · [Local coordinates](../src/avm2/input_target.cpp#L534) · [Shape C ABI](FVM_SCENE3D_CLIP_HIT_OWN_SHAPE.md) · [Coordinate C ABI](FVM_SCENE3D_CLIP_STAGE_TO_LOCAL.md)

This supports AVM2 geometric input targeting, not perspective rasterization. Spatial Scale9, screen-dependent strokes, dedicated button HitTest state, exact raster hits, 3D-space drag and mixed Loader versions require further work. AVM1 retains its old route.

Since 0.2523 [projective solid-fill rendering](AVM2_SPATIAL_RENDER.md) is integrated into direct raster and detached frame recording using the [device projection C ABI](FVM_SCENE3D_PROJECT_FILL_PATH_DEVICE.md). Spatial silhouettes and viewport outlines use the same path; strokes, bitmap/gradient, text and BitmapData.draw remain affine.

