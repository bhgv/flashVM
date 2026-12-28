# Wavefront MTL: bounded material library

[Русский](MTL.ru.md) · [OBJ](OBJ.md) · [C header](../include/modelio/mtl.h) ·
[Example](../examples/mtl_lookup/README.md)

MTL is a separate host-supplied memory span, not a graphics API or an
implicit resource loader. A library preserves declaration order and original
byte names, and stores supported classic material values and opaque map
paths in independent arrays. The OBJ mesh and its indexed triangles are
unchanged. No file, path normalization, URI fetching or texture decoding.

| Supported directive | Stored representation |
| --- | --- |
| newmtl | Nonempty trimmed byte name, including interior spaces; case-sensitive. |
| Ka, Kd, Ks, Ke, Tf | Exactly three finite nonnegative float RGB values; no clamp to 1. |
| Ns | Float shininess 0..1000. |
| Ni | Positive finite float optical density. |
| d, Tr | Float 0..1, normalized to opacity (1-Tr for Tr); both together or repeated are rejected. |
| illum | Unsigned decimal integer 0..10. |
| map_Ka, map_Kd, map_Ks, map_Ke, map_Ns, map_d | Nonempty opaque path span. |
| bump or map_bump, disp, decal | Opaque bump, displacement or decal path. |

A property mask identifies supplied fields. Unspecified opacity and optical
density are 1, other scalars and RGB are zero; these are storage defaults,
not a promise of shading defaults. Repeated properties or texture slots
within a declaration reject. Duplicate declarations are retained but
[lookup](modelio_mtl_find.md) returns AMBIGUOUS. Text spans have sizes, not NUL
terminators. Blank lines, comments, CR/LF/CRLF and a final line without newline
are admitted. Control bytes in statements, line continuation, spectral/XYZ
colors, d -halo, texture options starting with '-' and unrecognized directives
(including PBR extensions) are not interpreted. Do not feed a returned
path to a filesystem without host capability and path validation.

## API

- [modelio_mtl_decode](modelio_mtl_decode.md) — count and validate, then fill exact-size allocations, bounded by the supplied retained byte cap.
- [modelio_mtl_encode](modelio_mtl_encode.md) — canonical text with exact output cap and transactional results.
- [modelio_mtl_find](modelio_mtl_find.md) — exact byte comparison against one decoded library; explicit missing/ambiguous results.
- [modelio_mtl_free](modelio_mtl_free.md) — release all owned arrays.

[Canonical export](modelio_mtl_encode.md) retains order, explicitly supplied properties and exact paths; Tr becomes d, map_bump becomes bump. Map options, cross-library
resolution, secure VFS/texture loading, PBR translation, actual rendering,
guest admission and the AS3 viewer remain separate.

[Reader](../src/mtl_read.c) · [Writer](../src/mtl_write.c) · [Writer test](../tests/mtl_write_test.c) · [Independent test](../tests/mtl_test.c).
