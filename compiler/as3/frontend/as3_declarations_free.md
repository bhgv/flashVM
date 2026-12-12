# as3_declarations_free

[Русский](as3_declarations_free.ru.md) · [Frontend](README.md) ·
[Declaration](frontend.h#L85) · [Implementation](declarations.c#L119)

`void as3_declarations_free(As3Declarations *declarations)` frees the
owned array returned by [as3_collect_declarations](as3_collect_declarations.md).
The structure remains with the caller. The function sets its pointer and
count to zero. A null pointer or an empty result is accepted.

Use the C99 target `as3_frontend`. The call accesses only the result and
the allocation it owns. Finish all reads of its items before freeing it.
The [collection example](as3_collect_declarations.md) shows the whole lifetime.
