# AS3 tutorial: reusable gradient data

[Русский](README.ru.md) · [Source](GraphicsGradientFillTutorial.as) · [API](../../../doc/AVM2_SWF10_GRAPHICS_GRADIENT_FILL.md)

Use a record when drawing the same editable gradient with multiple shapes. `GraphicsGradientFill` keeps the supplied `Array` and `Matrix` references. A call to `drawGraphicsData` copies the current numerical paint, so changing the input later does not recolor a previously drawn rectangle.

## Build and run

Prepare the `player-images` build and pinned ASC as in the [SWF10 geometry tutorial](../swf10_geometry/README.md). From the repository root:

```sh
cmake --build build-r04 --target flashvm_tests_avm2_timeline
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline flashVM/examples/actionscript/swf10_graphics_gradient_fill/GraphicsGradientFillTutorial.as
```

The runner compiles with and without ASC optimization and executes each SWF in both interpreter and native JIT. No Stage3D or external images are needed.

## Walkthrough

1. The constructor prepares two RGB colors with corresponding alpha and positions. The positions span 0 to 255. `createGradientBox` places the ramp across the intended local 80 × 40 pixels.
2. A `GraphicsGradientFill` stores these live objects. `GraphicsPath` describes the rectangle, and `GraphicsEndFill` ends the current style. All three are held by the typed list.
3. `drawGraphicsData` publishes the entire list only on success. The retained path owns a numeric copy of the ramp and matrix, not the mutable input arrays.
4. Change the first color and translation on the original objects. The record's getters observe both edits; the old drawing does not. Hit testing distinguishes an interior from an exterior point.

Expected trace:

```text
live 65280 20
coverage true false
```

| API | Purpose and ownership |
|---|---|
| [GraphicsGradientFill](../../../doc/AVM2_SWF10_GRAPHICS_GRADIENT_FILL.md) | Retain typed Array/Matrix references; selectors checked at assignment. |
| [Matrix](../../../doc/GEOMETRY_CLASSES.md) | Create a gradient-space to local-pixel mapping. |
| [GraphicsPath](../../../doc/AVM2_SWF10_GRAPHICS_PATH_OBJECT.md) | Accumulate live commands and coordinates. |
| [Graphics.drawGraphicsData](../../../doc/FVM_GRAPHICS_CLIP_DRAW_DATA.md) | Synchronously copy and publish paint, with no callbacks or partial publication. |
| [hitTestPoint](../../../doc/AVM2_DISPLAYOBJECT_SPATIAL_HIT.md) | Check coverage at stage coordinates. |

Use a fresh call to modify the painted gradient. Invalid stop lengths, sparse or nonnumeric elements and singular matrices are rejected by the transactional batch; no partial shape is added. Managed objects need no manual disposal. [Independent pixel regression](../../../tests/avm2_graphics_gradient_data_render.cpp) checks the direct and detached raster beyond the tutorial trace.
