# as3_syntax_free

[Русский](as3_syntax_free.ru.md) · [Frontend](README.md) · [Implementation](declarations.c)

```c
void as3_syntax_free(As3SyntaxTree *tree);
```

Include `frontend.h` and link the C99 target `as3_frontend`. Pass a tree
previously filled by [as3_collect_syntax](as3_collect_syntax.md), a zero-initialized
tree or a null pointer. The function releases the owned nodes, clears the count
and sets the root to `AS3_SYNTAX_NONE`. The caller still owns the input source.
The function returns no value and can run independently of the parser when
the caller has exclusive access to that tree. See the collection example for
the complete lifetime.
