# modelio_stl_decode

[Русский](modelio_stl_decode.ru.md) · [Introduction](../README.md) · [Header](../include/modelio/stl.h)

Read one STL mesh from an accessible memory span. Link the C99 `modelio`
library; the declarations also support C89/C++98 callers.

```c
modelio_stl_status modelio_stl_decode(const void *data, size_t size,
    modelio_stl_format format, size_t max_triangles,
    modelio_stl_triangle **out, size_t *out_count);
```

| Parameter | Meaning |
| --- | --- |
| data | Non-null borrowed input pointer. No NUL terminator required. |
| size | Accessible input bytes; input must stay stable until return. |
| format | AUTO (0), ASCII (1) or BINARY (2) from the header. AUTO tests the exact binary length/count first, even with a header beginning with solid; use an explicit value if ambiguous. |
| max_triangles | Maximum permitted number of facets; 0 permits only an empty model. |
| out | Writable result pointer; receives library-owned allocation or NULL for empty mesh on success. |
| out_count | Writable result count in triangles; unchanged on failure. |

ASCII accepts one solid, case-sensitive keywords, printable ASCII names
and decimal numbers with optional exponent. Binary requires exact length,
IEEE binary32, little-endian records and zero per-facet attribute words.
Coordinates and normals must be finite; tiny decimal values may round to
zero. Stored winding is preserved; no unit assignment, deduplication, CAD
topology reconstruction or mesh repair. The solid name/binary header is not retained.

Returns OK, ARGUMENT for null pointers or invalid format, MALFORMED for
invalid syntax/length/numeric data, LIMIT for triangle or space-count
overflow, MEMORY for allocation failure or UNSUPPORTED for a binary
layout/attribute not supported by this profile. Both outputs are unchanged
on failure. The caller must release successful output with
[modelio_stl_free](modelio_stl_free.md); never overwrite an unreleased result
pointer. Multiple independent calls are synchronous and can run concurrently
with stable input and distinct result variables. No host files or GPU are accessed.

Example from a caller with an accessible `bytes` pointer and its `length`:

```c
modelio_stl_triangle *mesh = NULL;
size_t count = 0;
modelio_stl_status status = modelio_stl_decode(bytes, length,
    MODELIO_STL_AUTO, 100000u, &mesh, &count);
if (status == MODELIO_STL_OK) {
    /* Use mesh[0..count) until release; count may be zero. */
    modelio_stl_free(mesh);
}
```

See also [encode](modelio_stl_encode.md), [implementation](../src/stl.c),
[ASCII reader](../src/stl_ascii_read.c) and [binary codec](../src/stl_binary.c).
