# modelio_stl_encode

[Русский](modelio_stl_encode.ru.md) · [Introduction](../README.md) · [Header](../include/modelio/stl.h)

Encode an array of triangles to ASCII or binary STL in memory. Link `modelio`
(C99); public declarations are C89/C++98 callable.

```c
modelio_stl_status modelio_stl_encode(const modelio_stl_triangle *triangles,
    size_t count, modelio_stl_format format, size_t max_bytes,
    void **out, size_t *out_size);
```

| Parameter | Meaning |
| --- | --- |
| triangles | Borrowed contiguous triangle array, NULL permitted only with count 0. |
| count | Number of triangles, not bytes or vertices. |
| format | Required ASCII or BINARY; AUTO is invalid for output. |
| max_bytes | Maximum permitted output byte length, including header. |
| out | Writable result pointer; owns a new allocated buffer on success. |
| out_size | Writable output byte length; no implicit NUL terminator. |

The binary codec emits an 80-byte header, little-endian uint32 facet count,
50-byte records with IEEE binary32 values and zero attribute words. ASCII
emits a single named solid, decimal scientific representation with a dot
and nine fractional digits. No coordinate conversion or mesh repair occurs.
The name is generic; units, colors, scene objects and CAD surfaces are not
retained by STL output. All inputs must be finite. The encoder has a bounded
output allocation and must be called with a stable triangle array.

OK transfers ownership to the caller. ARGUMENT denotes invalid pointers or
format; LIMIT means the size cannot be represented or exceeds max_bytes;
MALFORMED means nonfinite input; MEMORY means allocation failure; UNSUPPORTED
denotes an unavailable numeric layout/format. Outputs are unchanged on
failure. Free successful output using [modelio_stl_free](modelio_stl_free.md).
The function is synchronous and independent calls can run concurrently with
stable inputs and separate outputs. As with other C library formatting,
do not change the process-global locale concurrently. The library never
opens a file; saving bytes requires host write authorization.

Example for an accessible array `mesh` of `count` triangles:

```c
void *bytes = NULL;
size_t length = 0;
modelio_stl_status status = modelio_stl_encode(mesh, count,
    MODELIO_STL_BINARY, 8u * 1024u * 1024u, &bytes, &length);
if (status == MODELIO_STL_OK) {
    /* Pass exactly length bytes to the host's authorized writer. */
    modelio_stl_free(bytes);
}
```

See [decode](modelio_stl_decode.md), [ASCII writer](../src/stl_ascii_write.c),
[binary codec](../src/stl_binary.c).
