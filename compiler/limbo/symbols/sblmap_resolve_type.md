# sblmap_resolve_type

[Русский](sblmap_resolve_type.ru.md)

Include [`sblmap.h`](include/sblmap.h) and link `limbo_sblmap`.

```c
const SblType *sblmap_resolve_type(const SblMap *map, const SblType *type);
```

Resolves a borrowed `type` tagged `@` through the type table of its owning
`map`. A direct type is returned unchanged. The function returns `NULL`
for a null type or an indexed type with no valid resolution, including
cyclic type aliases.

The result is borrowed until map destruction. The query runs without I/O
and can run concurrently with other readers. Resolve each member type in
the map that supplied the declaration. For example, for an array type
`array_type`, call `sblmap_resolve_type(map, array_type->element)` to
obtain the declared element layout.

[Implementation](src/functions.c) · [Frame slot types](sblmap_slot_type.md)
