# as3_program_free

[Русский](as3_program_free.ru.md) · [Frontend](README.md) · [Implementation](binding.c)

```c
void as3_program_free(As3Program *program);
```

Include `frontend.h` and link the C99 target `as3_frontend`. Pass a result
from [as3_bind_program](as3_bind_program.md), a zero-initialized program or
a null pointer. The function releases the syntax and binding arrays, clears
their counts and pointers, and sets `syntax.first_root` to `AS3_SYNTAX_NONE`.
The caller still owns the source and catalog. The function returns no value.
It can run independently of the parser when the caller has exclusive access
to the program. The binding example shows when to release the result.
