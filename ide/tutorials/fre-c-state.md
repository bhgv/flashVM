# 4. Register one method per context

[Русский](fre-c-state.ru.md) · [Course](fre-c-start.md) · [API](fre-c-api-context.md)

![Two contexts use one method table while keeping separate totals](images/fre-c-state.svg)

Append this code to `meter.c` after `add`. A single extension can serve multiple windows. Both call the same C function. Each needs its own context to keep a separate total.

```c
/* EN: Export one method and signal readiness to the owner.
 * RU: Опубликовать один метод и сообщить владельцу о готовности. */
static void start(void *data, const uint8_t *type, FREContext ctx,
    uint32_t *count, const FRENamedFunction **table)
{
    static const FRENamedFunction methods[] = {
        {(const uint8_t *)"add", NULL, add}
    };
    (void)data;
    (void)type;
    *table = methods;
    *count = 1;
    if (FREDispatchStatusEventAsync(ctx, (const uint8_t *)"meter.ready",
        (const uint8_t *)"info") != FRE_OK)
    {
        *table = NULL;
    }
}

/* EN: Use the context's own script slot. No native allocations.
 * RU: Данные в слоте контекста. Нативных выделений нет. */
static void initialize(void **data, FREContextInitializer *init,
    FREContextFinalizer *finish)
{
    *data = NULL;
    *init = start;
    *finish = NULL;
}
```

## Read the two initializers from the bottom up

On [open](../../flashVM/doc/FVM_FRE_EXTENSION_OPEN.md), `initialize` installs `start` as the context initializer. There is no shared application state or context finalizer here. The VM owns the script slot. If you allocate a native buffer instead, store it with [FRESetContextNativeData](../../flashVM/doc/FRESETCONTEXTNATIVEDATA.md) and free it in your context finalizer.

On [create](../../flashVM/doc/FVM_FRE_CONTEXT_CREATE.md), `start` receives the optional context type and a live FREContext. It writes one row to the host through `table` and `count`. The fields are the method name, optional data for this method and its address. Use static storage because the host reads the table after `start` returns. The name is copied. The host must keep code and functionData alive through finalization.

## Make startup observable

The initializer queues `meter.ready`. The host will receive it in lesson 5. This example requires that notification to succeed. The initializer returns void, so on failure we deliberately leave a count of one with a null table. Validation rejects this incomplete registration with `FVM_UNSUPPORTED` and rolls the context back. A count of zero would create a valid context with no methods.

## Check isolation

Create contexts A and B on one extension, then look up `add` separately on each. Send A 7, B 2 and A 5. The results should be 7, 2 and 12. A global static total would yield 7, 9 and 14. See the [context reference](fre-c-api-context.md) and [registration tests](../../flashVM/tests/fre_tables.cpp).

[Previous](fre-c-counter.md) · [Next](fre-c-notify.md)
