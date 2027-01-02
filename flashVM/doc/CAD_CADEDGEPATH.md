# CAD.edgePath

[Русский](CAD_CADEDGEPATH.ru.md) · [CAD module](CAD_MODULE.md) · [CAD.sweepSections](CAD_CADSWEEPSECTIONS.md) · [CAD.faceAt](CAD_CADFACEAT.md)

Return an existing nondegenerate topological edge as a one-edge wire, preserving its curve and representation on its parent face. Use it as a support-surface spine rather than approximating the edge with points.

`CAD.edgePath(shape, index)`

- `shape`: a live handle in the same CAD open.
- `index`: one-based ordinal of a unique topological edge. Ordinals are local to the shape; not persistent topology names.

Returns a new String handle. Invalid handles, nonintegral/zero/negative index or degenerate edge: INVALID_ARGUMENT. A positive integer outside the edge table: NOT_FOUND. Kernel rejection: ERROR; output/shape capacity or allocation failure: OUT_OF_MEMORY. Input remains available. The wire shares the edge's exact underlying geometry, retains it after the source handle is dropped, and is released through CAD.drop/CAD.clear. A support operation must still receive the matching live face. Call only in the owning local CAD context, synchronously via the normal extension ABI.

```actionscript
import flashvm.Extensions;
var CAD:Object = Extensions.CAD;
var boundary:String = CAD.wire("0 0 0 0 0 5 0 3 5 0 3 0", 1);
var face:String = CAD.face(boundary);
var spine:String = CAD.edgePath(face, 1);
```

The selected edge is the first edge of the rectangular face, along the Z direction. A later support-frame sweep takes `spine` and `face` as distinct handles. [Implementation](../../external/occt/extension/cad_profiles.cpp) · [Regression](../tests/native_module/cad_guided_sweeps.inc).
