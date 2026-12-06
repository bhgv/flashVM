# sblmap_local

[Русский](sblmap_local.ru.md)

```c
const char *sblmap_local(const SblMap *map, size_t pc, uint32_t offset);
```

Returns the borrowed name of a parameter or local variable at the byte
offset `offset` in the function containing logical Dis instruction `pc`.
The name is valid until `sblmap_destroy(map)`. The query is read-only.

The result is `NULL` for an absent map, unknown function, unnamed slot or
an offset that has multiple declared names. Slot metadata does not establish
whether the variable is live or initialized at a particular instruction.
