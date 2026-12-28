# modelio_glb_free_bytes

[Русский](modelio_glb_free_bytes.ru.md) · [GLB](GLB.md) · [Header](../include/modelio/glb.h) · [Source](../src/glb.c)

```c
void modelio_glb_free_bytes(void *bytes);
```

Release a buffer returned by [modelio_glb_encode](modelio_glb_encode.md) once; NULL is accepted. Do not pass borrowed GLB input or an interior pointer. No result or I/O.

[Example](../examples/glb_roundtrip/README.md).
