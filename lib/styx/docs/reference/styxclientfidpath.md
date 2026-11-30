# styxclientfidpath

[Русский](styxclientfidpath.ru.md) · [Declaration](../../client/client.h) · [Implementation](../../client/fid.c)

```c
const char *styxclientfidpath(const StyxFid *fid);
```

Borrow the path recorded by the walk until the caller clunks `fid`. A walked root has path `.`. A NULL fid or absent path returns NULL. Reading the path performs no network I/O and allocates no memory.
