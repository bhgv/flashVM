# swl_emit_uncompressed

[Русский](swl_emit_uncompressed.ru.md) · [SWL](README.md) · [Declaration](include/swl.h) · [Implementation](src/linker.c)

Use this function when the consumer needs an SWF 8 with an FWS signature and
an uncompressed body. Available since SWL 0.3.18. For zlib-compressed CWS, call
`swl_emit` with the same arguments.

```c
#include "swl.h"

int swl_emit_uncompressed(SwlContext *context, SwlWriter writer, void *user,
                          char *error, size_t capacity);
```

Link with `swl_core`. Add at least one object or resource to the borrowed
`context`. The library calls the required `writer` synchronously with `user`
and the complete file once assembly succeeds. The byte buffer is valid only
for the duration of the callback. Return nonzero from the callback after
consuming every byte. The optional error buffer `error` has `capacity` bytes.

The function returns 1 for a successful assembly and write, or 0 for an invalid
context, rejected extension requirements, size or allocation failure, or a
failed writer. A failed writer may have already written bytes. The function
retains no output buffer and leaves the context available for later calls.
Serialize calls on a shared context. A writer may block the caller.

The command-line equivalent uses the [same linking stages](README.md).

```sh
swl link plain.swf --uncompressed application.swo
```
