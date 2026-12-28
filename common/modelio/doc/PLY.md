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
| Optional second element face (positive count) | One list named vertex_indices or vertex_index; integer count and indices; at least three indices per polygon |
| Header | LF or CRLF; comment and obj_info; arbitrary admitted vertex-property order |

Integer types char/uchar/short/ushort/int/uint and their explicit 8/16/32-bit
aliases are admitted for lists; float32 and float64 alias float and double.
Color channels use uchar/uint8. Unknown properties/elements, incomplete
attribute groups, invalid indices, nonfinite geometry, truncation and extra
body bytes (apart from ASCII whitespace) reject rather than silently lose data.
Float64 import is rounded to host float; source comments, order and spelling
are not retained. The canonical writer outputs float geometry, optional
normals and RGBA, uint32 list counts and zero-based indices, and omits the
face element for point clouds. Faces stay polygons; no triangulation or
mesh repair. The retained byte cap includes struct and all arrays; output
has its own independent cap. Both paths count/validate before allocation.

## API

- [modelio_ply_decode](modelio_ply_decode.md) — decode a bounded memory span.
- [modelio_ply_encode](modelio_ply_encode.md) — serialize in a selected encoding.
- [modelio_ply_free](modelio_ply_free.md) — release decoded mesh.
- [modelio_ply_free_bytes](modelio_ply_free_bytes.md) — release output bytes.

[Header parsing](../src/ply_header.c) · [Scalar decoding](../src/ply_scalar.c) ·
[Mesh decoding](../src/ply_read.c) · [Writer](../src/ply_write.c) · [Tests](../tests/ply_test.c).

Arbitrary vertex/face attributes, edges, UVs, textures, materials, scene
conversion, CAD, guest bindings and rendering are not implemented here.
