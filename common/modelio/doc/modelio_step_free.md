# modelio_step_free

[Русский](modelio_step_free.ru.md) · [ModelIO](../README.md) · [Header](../include/modelio/step.h)

```c
void modelio_step_free(void *buffer);
```

Link `modelio_step`. Releases the owned buffer from a successful
[modelio_step_transcode](modelio_step_transcode.md). NULL is a no-op; never
free another allocator's pointer, borrowed input, or the same result twice.
No return status; after the call the result is invalid. Free only after all
consumers complete; the function does not manage their synchronization.
