# modelio_mtl_decode

[Русский](modelio_mtl_decode.ru.md) · [MTL](MTL.md) · [C header](../include/modelio/mtl.h) · [Source](../src/mtl_read.c)

```c
#include <modelio/mtl.h>
modelio_mtl_status modelio_mtl_decode(const void *data, size_t size,
    size_t max_library_bytes, modelio_mtl_library **out);
```

Borrowed stable nonnull input of accessible length size, including a nonnull
span of length zero. max_library_bytes includes the public library struct,
material array and retained string bytes; it excludes borrowed input,
constant stack scratch and allocator metadata. Two linear passes count and
validate, then fill exact-size allocations. A successful empty file returns
an allocated empty library. Publish *out only on success. ARGUMENT for null
required pointers, MALFORMED for invalid records/values, LIMIT for memory
budget refusal, MEMORY for allocation failure, UNSUPPORTED for excluded
grammar. Release with [modelio_mtl_free](modelio_mtl_free.md).

Typed options in each material are included in the retained byte budget; see [grammar and ABI](MTL.md#typed-map-options-02742). Rebuild clients against the enlarged material record.
