# modelio_obj_triangulate

[Русский](modelio_obj_triangulate.ru.md) · [OBJ](OBJ.md) · [C header](../include/modelio/obj_triangulate.h) · [Example](../examples/obj_triangulate/README.md)

A separate C99 data operation, no graphics SDK. Derive triangles from the
original indexed polygons without modifying the mesh or welding vertices.

```c
#include <modelio/obj_triangulate.h>
modelio_obj_status modelio_obj_triangulate(const modelio_obj_mesh *mesh,
    size_t max_bytes, size_t max_work, modelio_obj_triangle **out, size_t *out_count);
void modelio_obj_triangles_free(modelio_obj_triangle *triangles);
```

- `mesh`: borrowed, stable accessible OBJ arrays, contiguous face spans;
  only referenced positions are read. Optional UV/normal indices are validated,
  but their attribute values are not interpreted.
- `max_bytes`: maximum logical peak allocation, including the complete triangle
  result and reusable work array for the largest face; excludes input and allocator metadata.
- `max_work`: caller's maximum traversal/predicate units, charged before
  execution (including preflight, projection, edge-pair checks and ear search).
  This is a work cap, not a time estimate or a stable complexity counter.
- `out`, `out_count`: distinct writable outputs; published only after the
  entire mesh succeeds. Empty faces/corners return NULL and zero.
- Each [modelio_obj_triangle](../include/modelio/obj_triangulate.h#L15) contains
  `face` (original face index) and three indices into `mesh->corners`, not
  the position array. The source winding is preserved; use the original
  face to look up group/material/smoothing directives and corners for UVs/normals.
  Release the triangle allocation with [modelio_obj_triangles_free](../include/modelio/obj_triangulate.h#L35).

The deterministic ear-clipping reference accepts simple planar convex or
concave polygons with finite XYZ and optional W=1. It normalizes displacements,
checks planar distance (relative tolerance 1e-6) and projects to the dominant
plane. Normalized area tolerance 1e-12 rejects degenerate turns; edge contact
or crossing between nonadjacent edges is rejected. Collinear consecutive
vertices are rejected rather than removed. A candidate ear must be convex
and contain no other surviving corner, including on its boundary.
Nonplanar faces and W other than 1 are unsupported; holes are not represented.
Per-face n corners yield n-2 triangles on success, in input face order.
No tessellation of curves, CAD surfaces, material resolution or renderer
integration. Near-degenerate inputs can be rejected conservatively.

Results ([status enum](../include/modelio/obj.h)): OK, ARGUMENT for missing
required arrays/outputs, MALFORMED for invalid index/span/geometry, LIMIT
for budget, MEMORY for allocation failure, UNSUPPORTED for nonplanarity
or homogeneous W outside the subset. Any failure leaves both outputs untouched.

[Implementation](../src/obj_triangulate.c#L249) · [Declaration](../include/modelio/obj_triangulate.h#L29) · [Independent test](../tests/obj_triangulate_test.c)
