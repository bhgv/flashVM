# fvm_sunified_write

[Русский](fvm_sunified_write.ru.md) · [Header](../../include/flashvm/sunified.h) · `Unibus::wire`

```c
FVM_SResult fvm_sunified_write(unsigned long tag, const void *body, size_t size,
    void *out, size_t capacity, size_t *used);
```

Pass a UInt32 tag and `size` body bytes. A null body is valid when size is zero. Pass a writable `out` buffer with its exact capacity, or NULL and zero capacity to measure. Body and output must be disjoint.

`FVM_S_OK` publishes the exact frame size in `used`. An invalid argument or insufficient capacity leaves outputs untouched. The function allocates no memory and uses no shared state.
