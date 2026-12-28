# modelio_glb_free_bytes

[English](modelio_glb_free_bytes.md) · [GLB](GLB.ru.md) · [Заголовок](../include/modelio/glb.h) · [Исходник](../src/glb.c)

```c
void modelio_glb_free_bytes(void *bytes);
```

Один раз освободить буфер, созданный [modelio_glb_encode](modelio_glb_encode.ru.md); NULL допустим. Не передавать заимствованный вход GLB или указатель внутрь буфера. Без результата или I/O.

[Пример](../examples/glb_roundtrip/README.ru.md).
