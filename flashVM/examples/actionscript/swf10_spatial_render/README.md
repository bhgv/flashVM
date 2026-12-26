# AS3 tutorial: perspective fill, viewport and mask

[Русский](README.ru.md) · [SpatialRenderTutorial.as](SpatialRenderTutorial.as) · [Support scope](../../../doc/AVM2_SPATIAL_RENDER.md)

## Build and run

From the repository root after configuring player-images and obtaining ASC/playerglobal (see [test instructions](../../../tests/fixtures/avm2/swf10/run_asc_trace.py)):

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_render
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_scene3d_render \
  flashVM/examples/actionscript/swf10_spatial_render/SpatialRenderTutorial.as
```

The runner compiles SWF10, executes the first frame in interpreter and JIT, draws directly and through a detached raster recording. It checks interior pixels and matching frames with identity and scaled host views.

## Walkthrough

1. Draw a flat dark background. Set container z=250 with its own camera of focal length 250 and center (20,20).
2. Add a red rectangle, clip it by its ancestor scrollRect and an independent spatial mask. The visible intersection is x=90..110, y=80..100.
3. Add a tilted yellow contour with a Bezier curve and an independent Matrix3D. A green rectangle behind the eye must not paint.
4. Add a flat blue rectangle; its original position remains.

Stage pixel probes: (95,90) red; (85,90), (105,105), (230,50) background; (180,115) yellow; (15,15) blue. The eye-crossing cyan shape is probed at (260,200) and (300,230), and the opaque spatial background at (50,50).

## API

| AS3 API | Purpose |
|---|---|
| [Matrix3D](../../../doc/AVM2_SWF10_GEOMETRY.md) | Spatial matrix. |
| [PerspectiveProjection](../../../doc/AVM2_SWF10_GEOMETRY.md) | Camera center and focal length. |
| [Transform](../../../doc/AVM2_TRANSFORM_MATRIX3D.md) | Attach matrix and camera. |
| [Spatial rendering](../../../doc/AVM2_SPATIAL_RENDER.md) | Stage fill, mask and viewport. |

This is SWF10 display-list rendering, not Stage3D. Strokes, textures, gradients and text do not yet have correct perspective rasterization.
