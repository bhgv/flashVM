# sblmap_slot_type

[Русский](sblmap_slot_type.ru.md)

Include [`sblmap.h`](include/sblmap.h) and link `limbo_sblmap`.

```c
const SblType *sblmap_slot_type(const SblMap *map, size_t pc, size_t index);
```

Returns the declared type of slot `index`, in the same declaration order as
`sblmap_slot`. The logical Dis instruction index `pc` selects the function.
An absent map, missing slot or reused byte offset returns `NULL`.

The layout is borrowed until the map is destroyed. The query only reads the
map and may run concurrently with other readers. The layout describes declared
fields and their byte offsets. A debugger still checks the actual frame layout
and whether it can read the storage at that stop.

For example, pass the result of `sblmap_slot_type(map, pc, 0)` to
[`sblmap_resolve_type`](sblmap_resolve_type.md) to read the first declaration's
concrete type.

[Implementation](src/functions.c) · [Frame names](sblmap_local.md)
