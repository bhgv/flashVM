# modelio_mtl_find

[Русский](modelio_mtl_find.ru.md) · [MTL](MTL.md) · [C header](../include/modelio/mtl.h) · [Source](../src/mtl_read.c)

```c
#include <modelio/mtl.h>
modelio_mtl_status modelio_mtl_find(const modelio_mtl_library *library,
    const void *name, size_t name_size, size_t *out_index);
```

Borrow the decoded library and exact nonempty name bytes; name does not need
a trailing NUL. Useful for the retained OBJ usemtl argument. Search in
declaration order without allocation. OK sets the zero-based index of exactly
one match; NOT_FOUND or AMBIGUOUS leaves the index unchanged. ARGUMENT for
missing pointers, zero name size or invalid name span. Linear in declaration
count plus compared bytes; no global material registry or path resolution.
