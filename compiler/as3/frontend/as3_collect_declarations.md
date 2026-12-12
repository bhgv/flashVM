# as3_collect_declarations

[Русский](as3_collect_declarations.ru.md) · [Frontend](README.md) ·
[Declaration](frontend.h#L80) · [Implementation](declarations.c#L92)

Link the C99 target `as3_frontend` and include `frontend.h`.
`as3_collect_declarations(data, size, out, diagnostic)` drives the same Coco/R
parse as `as3_check`, recording declarations as their grammar rules run.
It accepts the source as `data` and its byte count, up to 2 MiB.

Pass a non-null empty `As3Declarations` as `out` and an optional
`As3Diagnostic`. Success returns 1 and transfers ownership of `out->items`.
The items appear in source order. Each record has a grammatical kind, parent
index and half-open byte ranges for the declaration and its name. A qualified
name range covers its source spelling, including trivia between tokens. Use
`AS3_DECL_NO_PARENT` for a translation-unit declaration. An unnamed package
has a zero-length name. Range offsets refer to the caller's original bytes.

Failure returns 0. The output is empty, with the first parser diagnostic
when requested. Diagnostic code −5 indicates allocation or declaration
limit exhaustion. The tree has a limit of 65,536 declarations. Input remains
with the caller. Serialize calls with the other C APIs of this frontend.

```c
As3Declarations tree = {0};
As3Diagnostic diagnostic;
int ok = as3_collect_declarations(source, source_size, &tree, &diagnostic);
/* Read tree.items when ok is nonzero. */
as3_declarations_free(&tree);
```

[Free the result](as3_declarations_free.md) ·
[Declaration regression](tests/declarations.c).
