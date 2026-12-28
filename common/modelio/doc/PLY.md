# PLY — bounded polygon and point-cloud exchange

[Русский](PLY.ru.md) · [C header](../include/modelio/ply.h) · [Tutorial](../examples/ply_roundtrip/README.md) · [Format plan](ARCHITECTURE.md)

The standalone C99 codec supports a strict subset of PLY 1.0 in ASCII,
binary little-endian and binary big-endian. It reads stable memory and
writes independently owned bytes, without graphics, native file handles,
or an external loader. See the [original PLY format description](https://gamma-web.iacs.umd.edu/POWERPLANT/papers/ply.pdf).

| Admitted schema | Representation |
| --- | --- |
| First element vertex (count may be zero) | XYZ, float or double input; finite float storage |
| Optional nx, ny, nz | Complete float/double group, no normalization |
| Optional red, green, blue; optional alpha with RGB | Complete uchar RGB, straight alpha; white and alpha 255 by default |
| Optional vertex UV | Complete float/double pair u/v, s/t or texture_u/texture_v; one naming convention |
| Optional face element after vertex | One list named vertex_indices or vertex_index; integer count and indices; at least three indices per polygon |
| Optional face texcoord | One list of 2 real scalars per corner, in the same order as the indices |
| Optional face nx/ny/nz and RGB(A) | Complete float/double normal and/or uchar RGB with optional alpha; arbitrary order among face lists |
| Optional edge element after vertex | Two scalar integer vertex1/vertex2 indices, optional independent uchar RGB(A) |
| Header | LF or CRLF; comment and obj_info; arbitrary admitted vertex-property order |

Integer types char/uchar/short/ushort/int/uint and their explicit 8/16/32-bit
aliases are admitted for lists; float32 and float64 alias float and double.
Color channels use uchar/uint8. Unknown properties/elements, incomplete
attribute groups, invalid indices, nonfinite geometry, truncation and extra
body bytes (apart from ASCII whitespace) reject rather than silently lose data.
Float64 import is rounded to host float; source comments, order and spelling
are not retained. The canonical writer outputs float geometry, optional
independent vertex/face normals, RGBA and UV, uint32 list counts and zero-based indices, and omits the
face element for point clouds without explicit face attribute flags. Faces stay polygons; no triangulation or
mesh repair. The retained byte cap includes struct and all arrays; output
has its own independent cap. Both paths count/validate before allocation.

## Texture coordinates and ABI (0.2745)

PLY allows application-defined properties. This profile admits the
[common vertex UV naming conventions and face UV convention](https://github.com/mikedh/trimesh/blob/main/trimesh/exchange/ply.py).
The vertex `uv[2]` field is present when MODELIO_PLY_UV is set, zero otherwise.
Float/double values must be finite and representable as float; negative
or greater-than-one values are not clamped, flipped, or normalized.
One complete naming pair is required; duplicate semantic lanes and mixed
pairs reject. The canonical writer emits `s` and `t`.

MODELIO_PLY_CORNER_UV indicates an independent owned `corner_uv` array
of exactly 2*index_count floats. For face f and zero-based corner j,
use `corner_uv[2*(f.first_index+j)]` and the next scalar.
The optional texcoord list uses an integer scalar count (exactly twice
polygon size, at most UINT32_MAX) and float/double items, not indices.
A zero-face texcoord element is excluded. Read either order; write canonical
`property list uint float texcoord` after indices. Both UV domains can
coexist; do not merge vertices across seams or silently choose one.
Indices and UV count are validated together before publication. Retained
cap includes two floats per corner only if enabled; vertex stride and
mesh struct always grow. **Rebuild clients and library together**:
the public modelio_ply_vertex and modelio_ply_mesh sizes changed.
No texture image loading, filename preservation or material binding.

[UV verification](../tests/ply_uv_test.c): all three encodings, independent
binary LE/BE, reversed face property order, duplicate/incomplete schemas,
seams, f64 rounding, signed zero, nonfinite values, exact caps and rollback.

## Explicit edges (0.2749)

Line models, separately colored wire edges and polygon meshes can contain
an independent edge element. After vertex, edge and face are admitted in
either relative order, once each. Edge requires scalar integer vertex1 and
vertex2: nonnegative zero-based indices of existing vertices. Any admitted
property order is accepted. Complete uchar RGB and optional alpha alongside
RGB are independent of vertex color. Unknown/duplicate fields, incomplete
groups and out-of-range indices reject. Preserve edge direction, loops,
duplicates and independent colors as authored; do not infer edges from
polygons, deduplicate or change polygon topology.

[modelio_ply_edge](../include/modelio/ply.h) stores vertex[2] and straight
rgba[4], white when absent and alpha 255 when absent. MODELIO_PLY_EDGE_RGB
and MODELIO_PLY_EDGE_ALPHA are independent of vertex color flags. The mesh
owns edges[edge_count]; NULL for zero count. Canonical output after face:
edge, uint vertex1/vertex2, then explicitly present uchar colors. Empty
colored schemas are retained; an empty uncolored edge element may be
omitted. The retained cap includes edge_count*sizeof(modelio_ply_edge) and
the larger mesh descriptor. **Rebuild library and clients together**:
modelio_ply_mesh has grown.

[Edge regression](../tests/ply_edge_test.c) checks independent ASCII/binary
fixtures, both relative edge/face orders, reordered fields, separate colors,
loops/duplicates, three encodings, exact caps, truncation and rollback.

## Independent face attributes (0.2751)

Each polygon owns a separate finite, unnormalized normal (float/double
input, canonical float storage/export) and/or straight RGB(A) (uchar).
The schema flags MODELIO_PLY_FACE_NORMALS, MODELIO_PLY_FACE_RGB and
MODELIO_PLY_FACE_ALPHA are independent of corresponding vertex/edge flags.
Alpha requires RGB; incomplete groups, duplicate lanes, unknown properties,
nonfinite/out-of-range values reject. Normals default to zero and RGBA to
white/255 if absent. Do not normalize, interpolate, or infer face attributes
from vertices or edges. Input can interleave the scalar fields with both
index and corner UV lists in any order; canonical output orders indices,
optional corner UV, normal and RGBA. Empty face elements preserve explicit
normal/color schema, but not a corner UV list. Retained cap includes
face_count*sizeof(modelio_ply_face), including the newly added fields.
**ABI changed: rebuild clients and library together.**

[Independent regression](../tests/ply_face_attributes_test.c) covers two
distinct polygons, independent vertex/edge colors, interleaved lists and
scalars, binary32/64, three encodings, empty/default attributes, exact
caps, every truncated binary prefix, invalid groups and transactional output.

## API

- [modelio_ply_decode](modelio_ply_decode.md) — decode a bounded memory span.
- [modelio_ply_encode](modelio_ply_encode.md) — serialize in a selected encoding.
- [modelio_ply_free](modelio_ply_free.md) — release decoded mesh.
- [modelio_ply_free_bytes](modelio_ply_free_bytes.md) — release output bytes.

[Header parsing](../src/ply_header.c) · [Scalar decoding](../src/ply_scalar.c) ·
[Mesh decoding](../src/ply_read.c) · [Writer](../src/ply_write.c) · [Tests](../tests/ply_test.c).

Arbitrary vertex/face/edge attributes, textures, materials, scene
conversion, CAD, guest bindings and rendering are not implemented here.
