# Indexed OBJ polygons — memory-only C API

[Русский](OBJ.ru.md) · [ModelIO](../README.md) · [C header](../include/modelio/obj.h) · [Tutorial](../examples/obj_roundtrip/README.md)

## Data and format

The codec retains separate position (XYZ, optional homogeneous W), texture
coordinate (one to three components), and normal (XYZ) arrays. A face points
to an ordered contiguous run of at least three corners. Each corner has a
zero-based position index and optional independent texture and normal indices;
`MODELIO_OBJ_NO_INDEX` denotes a missing attribute. There is no vertex welding,
automatic normal generation, homogeneous division or unit conversion.

Admitted records: `v`, `vt`, `vn`, `f`; `o`, `g`, `s`, `usemtl`, and
`mtllib` directives retain their order relative to faces and trimmed argument
byte spans. Empty o/g names are accepted. Names may contain non-ASCII bytes;
the codec does not interpret their encoding or open them as files. All four
corner forms (v, v/vt, v//vn, v/vt/vn), positive indices into already-declared
arrays and negative relative indices are supported. Index zero, missing required
components, malformed slash forms, overflow and out-of-range indices reject.
CR, LF, CRLF, inline comments and missing terminal newline are accepted. Other
records, line continuation, forward references, free-form surfaces, lines and
points are unsupported or reject as malformed; the OBJ decoder never parses or opens MTL itself. Decode a separately supplied [MTL library](MTL.md) and resolve exact usemtl bytes through modelio_mtl_find.

Polygons, including concave faces, are retained without triangulation. Canonical
output declares the arrays first, then directives/faces, with positive
one-based indices and normalized decimal coordinates. Comments and original
relative index spelling are not retained; geometry and directive order are.
The separate [bounded triangulator](modelio_obj_triangulate.md) derives triangles
from simple planar concave polygons without altering the input. No scene hierarchy, material interpretation, automatic
texture loading, renderer or ActionScript/Limbo object binding is implied.

## Read and write

```c
#include <modelio/obj.h>

modelio_obj_status modelio_obj_decode(const void *data, size_t size,
    size_t max_mesh_bytes, modelio_obj_mesh **out);
modelio_obj_status modelio_obj_encode(const modelio_obj_mesh *mesh,
    size_t max_bytes, void **out, size_t *out_size);
void modelio_obj_free(modelio_obj_mesh *mesh);
void modelio_obj_free_bytes(void *bytes);
```

| Parameter | Contract |
| --- | --- |
| data, size | Non-null accessible input span, stable throughout both passes; no terminal NUL needed. |
| max_mesh_bytes | Retained bytes including the mesh struct and all seven arrays; excludes borrowed input and allocator metadata. |
| out (decode) | Receives one owned mesh only on complete success; empty input permits an empty mesh. |
| mesh (encode) | Stable caller-owned arrays, valid counts, contiguous faces and ordered directives. |
| max_bytes | Maximum exact encoded byte count; output has no NUL terminator. |
| out, out_size (encode) | Owned contiguous output and exact accessible size only on success. |

Results: OK, ARGUMENT (null/missing arrays), MALFORMED (bad numeric data,
topology or metadata), LIMIT (budget or representation), MEMORY (allocation),
UNSUPPORTED (unadmitted record/continuation or numeric formatting). Output
variables are unchanged on failure. Decoder owns no global state. Input remains
borrowed; decoded output is editable, and its arrays are released together by
modelio_obj_free. Encoded bytes are released by modelio_obj_free_bytes.
Do not pass a caller-created mesh to the release function. All external I/O,
including MTL resolution, belongs to the host's VFS or other resource service.

[Decoder](../src/obj_read.c) · [Encoder](../src/obj_write.c) · [Shared decimal codec](../src/text_decimal.c) · [Regression](../tests/obj_test.c).
