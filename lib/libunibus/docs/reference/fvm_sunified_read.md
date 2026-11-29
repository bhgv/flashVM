# fvm_sunified_read

[Русский](fvm_sunified_read.ru.md) · [Header](../../include/flashvm/sunified.h) · `Unibus::wire`

```c
FVM_SResult fvm_sunified_read(const void *input, size_t size, size_t limit,
    FVM_SUnified *view);
```

Pass the readable `input` and its extent, a positive maximum for the encoded L, and writable `view` storage. Success publishes one borrowed frame. Advance by `view.size` when another record follows and keep the source buffer alive while using the view.

`FVM_S_MORE` requests additional bytes. Invalid framing, a breached limit or a failed CRC leaves the result unchanged. The reader allocates no memory and performs no I/O.
