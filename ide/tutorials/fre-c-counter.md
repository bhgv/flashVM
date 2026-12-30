# 3. Implement add in C

[Русский](fre-c-counter.ru.md) · [Course](fre-c-start.md) · [API](fre-c-api-context.md)

![Adding five to seven gives twelve. A sum above INT32_MAX leaves the last value intact](images/fre-c-counter.svg)

Create a directory called `meter` beside the repository. Start a new file `meter.c` there. Copy the following block, then append the C blocks from lessons 4–6 in order. The last lesson supplies the build file. The [public headers](../../flashVM/include/flashvm/fre.h) are part of FlashVM.

## Define the contract

The first call starts at zero. Each call accepts one signed 32-bit increment. The result is a Number containing the new total. A bad argument or a sum outside the signed range returns ActionScript null and preserves the previous total.

```c
#include "flashvm/fre.h"
#include "flashvm/function.h"
#include "flashvm/gc.h"
#include <stdio.h>
#include <string.h>

/* EN: Add one signed increment to this context. Return AS null on error.
 * RU: Прибавить знаковое приращение к счётчику. Ошибка даёт null AS. */
static FREObject add(FREContext ctx, void *data,
    uint32_t argc, FREObject argv[])
{
    FREObject prior, next;
    int32_t delta, total = 0;
    (void)data;
    if (argc != 1 || FREGetObjectAsInt32(argv[0], &delta) != FRE_OK)
    {
        return NULL;
    }
    if (FREGetContextActionScriptData(ctx, &prior) != FRE_OK ||
        (prior && FREGetObjectAsInt32(prior, &total) != FRE_OK))
    {
        return NULL;
    }
    if (FRENewObjectFromDouble((double)total + delta, &next) != FRE_OK ||
        FREGetObjectAsInt32(next, &total) != FRE_OK ||
        FRESetContextActionScriptData(ctx, next) != FRE_OK)
    {
        return NULL;
    }
    return next;
}
```

## Walk through add(5)

In `FREFunction` the context identifies this counter. The separate `data` pointer belongs to the method registration. Check `argc` before indexing `argv`. [FREGetObjectAsInt32](../../flashVM/doc/FREGETOBJECTASINT32.md) reads 5 from the first handle. It also accepts Boolean as 0 or 1. To require a Number, check `FREGetObjectType` first.

If the [script slot](../../flashVM/doc/FREGETCONTEXTACTIONSCRIPTDATA.md) contains 7, `prior` is a fresh handle to 7. A cleared slot gives NULL and leaves our local total at zero. Each handle is valid for this callback only.

Adding two signed 32-bit integers can overflow C arithmetic. Converting the first operand to double before adding makes this sum exact on FlashVM. The second integer read checks the range before [saving the value](../../flashVM/doc/FRESETCONTEXTACTIONSCRIPTDATA.md). The stored copy survives the return. The handle expires.

## Predict the failure

With a fresh counter, try 2147483647, then 1, then −2. Expect 2147483647, null, 2147483645. A fractional increment such as 0.5 also returns null. See the [value reference](fre-c-api-values.md) for the distinction between an invalid argument and a rejected host call.

[Previous](fre-c-package.md) · [Next](fre-c-state.md)
