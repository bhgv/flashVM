# AS3 SWF10: a normal-width stroke in perspective

[Русский](README.ru.md) · [Source](ProjectiveStrokeTutorial.as) · [Expected trace](ProjectiveStrokeTutorial.trace.txt)

1. Create a MovieClip and add it to the Stage.
2. Set a perspective projection with positive focal length 100, centered at (0,0).
3. Attach Matrix3D with z=x and a compensating local-to-world x/y basis; the screen position is the origin plus local coordinate divided by depth factor 1+x/100.
4. Use lineStyle(12, color, 1, false, "normal", "round", "round"). Draw a quadratic curve and straight line: distant segments appear thinner instead of staying at the old affine location.

From repository root, using the pinned ASC import checkout described in [SWF10 fixtures](../../../tests/fixtures/avm2/README.md):

```sh
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline flashVM/examples/actionscript/swf10_projective_stroke/ProjectiveStrokeTutorial.as
```

The trace should say `projective stroke tutorial ready` in interpreter and JIT. The independent pixel fixture additionally verifies ordinary solid and gradient lines, retained bitmap strokes, overlapped alpha and horizon clipping.

- [Stroke style selectors](../../../doc/STROKE_CAPS.md): local caps and joins.
- [Native outline API](../../../doc/FVM_PATH_STROKE_OUTLINE.md): coverage union, projection and limitations.
- [Matrix3D and PerspectiveProjection](../../../doc/AVM2_SWF10_GEOMETRY.md): AS3 geometry types.

The green curve below the blue one uses `lineStyle(12, ..., false, "none")`: its width is constant in device pixels after perspective projection. [Centerline API and limits](../../../doc/FVM_SCENE3D_PROJECT_CENTERLINE_DEVICE.md).

For a shape query, use `card.hitTestPoint(90,85,true)`; expect true for the green screen stroke and false at (90,88). The query constructs coverage in logical Stage pixels through the [shared C ABI](../../../doc/FVM_SCENE3D_SCREEN_STROKE_OUTLINE_DEVICE.md).
