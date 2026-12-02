# sblmap_function

[Русский](sblmap_function.ru.md)

Use the function name from Limbo symbols when formatting a stack frame.

```c
#include "sblmap.h"

const char *sblmap_function(const SblMap *map, size_t pc);
```

Link with `limbo_sblmap`. Pass a map owned by the caller and the zero-based
logical Dis instruction index `pc`. When the function table is available,
the result is the name from the latest function start at or before that
instruction. An ADT method keeps its qualified name, such as `Fault.crash`.

The result is a NUL-terminated string borrowed until `sblmap_destroy(map)`.
A null map, an out-of-range PC or missing function information returns
`NULL`. The lookup uses the immutable map, allocates nothing and does no
I/O. Concurrent readers can share the map while its owner retains it.

For code that already resolved a frame's PC, this prints its symbol name
when available.

```c
const char *name = sblmap_function(map, pc);
if (name)
{
    printf("%s\n", name);
}
```

See the [C API](include/sblmap.h) for `sblmap_parse`, `sblmap_destroy` and
`sblmap_entry`, which provides the source range for the same PC.
