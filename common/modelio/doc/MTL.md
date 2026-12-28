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
colors, d -halo, unknown texture options and unrecognized directives
(including PBR extensions) are not interpreted. Do not feed a returned
path to a filesystem without host capability and path validation.

## Typed map options (0.2742)

Each nonempty maps[k] path has a separate map_options[k] record in
[modelio_mtl_material](../include/modelio/mtl.h). The common leading options
follow the [Wavefront MTL specification](https://www.paulbourke.net/dataformats/mtl/).
The codec stores metadata only, not the renderer's interpretation of it.

| Option | Field, permitted values |
| --- | --- |
| -o | offset[3], 1–3 finite signed floats; missing components 0 |
| -s | scale[3], 1–3 finite signed floats; missing components 1 |
| -t | turbulence[3], 1–3 finite signed floats; missing components 0 |
| -mm | base_gain[2], exactly two finite signed floats |
| -bm | bump_multiplier, one finite signed float, bump/map_bump only |
| -clamp, -blendu, -blendv, -cc | on or off; corresponding bit in switches when explicitly on |
| -imfchan | channel, one ASCII letter r/g/b/m/l/z |
| -texres | resolution, decimal integer 1..UINT_MAX |

The present mask is authoritative: absent values must not be interpreted
as renderer defaults. Leading options can be in any order, each at most
once. Vector fields consume up to three consecutive finite numeric tokens;
prefix a path beginning with an ambiguous numeric or dash token with
`./`. Once the path starts, interior spaces are preserved, not re-tokenized.
No quoted/escaped path syntax or path normalization. Unknown leading options
(e.g. -boost), -bm on other maps, and unknown directives are UNSUPPORTED;
duplicate options, absent path, invalid parameter or overflow are MALFORMED.
The writer expands vectors to three components and emits supplied options in
fixed order before the exact path. It rejects options without a map.
No validation of a path as a safe filesystem resource.

**ABI:** signatures and existing field offsets are unchanged, but
modelio_mtl_material is larger (nine fixed option records); rebuild callers
and the library together. Retained cap explicitly includes the enlarged
record; old byte caps may need adjustment. No per-option heap allocation.

[Option parser](../src/mtl_options.c) · [Independent test](../tests/mtl_options_test.c)
checks expected fields/canonical bytes, one-byte-short budgets, duplicate/
unknown options, signed values, defaults and forged records.

## API

- [modelio_mtl_decode](modelio_mtl_decode.md) — count and validate, then fill exact-size allocations, bounded by the supplied retained byte cap.
- [modelio_mtl_encode](modelio_mtl_encode.md) — canonical text with exact output cap and transactional results.
- [modelio_mtl_find](modelio_mtl_find.md) — exact byte comparison against one decoded library; explicit missing/ambiguous results.
- [modelio_mtl_free](modelio_mtl_free.md) — release all owned arrays.

[Canonical export](modelio_mtl_encode.md) retains order, explicitly supplied properties and exact paths; Tr becomes d, map_bump becomes bump. Remaining historical options, cross-library
resolution, secure VFS/texture loading, PBR translation, actual rendering,
guest admission and the AS3 viewer remain separate.

[Reader](../src/mtl_read.c) · [Writer](../src/mtl_write.c) · [Writer test](../tests/mtl_write_test.c) · [Independent test](../tests/mtl_test.c).
