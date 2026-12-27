# modelio_stl_free

[Русский](modelio_stl_free.ru.md) · [Introduction](../README.md) · [Header](../include/modelio/stl.h)

```c
void modelio_stl_free(void *buffer);
```

Release a buffer returned by [modelio_stl_decode](modelio_stl_decode.md) or
[modelio_stl_encode](modelio_stl_encode.md). Include modelio/stl.h and link
`modelio`. The argument is the original allocated pointer or NULL, not an
interior pointer, already-freed buffer or borrowed input. No return value
or filesystem access. Synchronous; the caller must ensure no other thread
accesses the allocation during or after release. Independent allocations
can be released independently. Reset caller variables if they might be reused.

```c
modelio_stl_free(mesh);
mesh = NULL;
count = 0;
```

[Implementation](../src/stl.c).
