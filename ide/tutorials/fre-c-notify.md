# 5. Receive a status and invoke add

[Русский](fre-c-notify.ru.md) · [Course](fre-c-start.md) · [API](fre-c-api-context.md)

![The first status waits in a 64-entry queue until the owner reads it](images/fre-c-notify.svg)

Switch to the host side of the same program. Append `run` to `meter.c`. The caller in lesson 6 supplies a VM owner, a context instance and a Function found in that instance.

```c
/* EN: Consume the initial event and check two calls on the owner thread.
 * RU: Принять начальное событие и проверить два вызова у владельца. */
static int run(FVM_Context *owner, FVM_FREContext *ctx, FVM_Object *fn)
{
    FVM_FREStatus event;
    FVM_Value arg, out;
    int i;
    if (fvm_fre_context_poll_status(ctx, &event) != FVM_OK ||
        strcmp(event.code, "meter.ready") || strcmp(event.level, "info"))
    {
        return 0;
    }
    printf("%s %s\n", event.code, event.level);
    for (i = 0; i < 2; ++i)
    {
        fvm_value_number(&arg, i == 0 ? 7 : 5);
        if (fvm_function_invoke(owner, fn, NULL, 1, &arg, &out) != FVM_OK ||
            out.type != FVM_VALUE_NUMBER || out.number != (i == 0 ? 7 : 12))
        {
            return 0;
        }
        printf("add(%.0f) = %.0f\n", arg.number, out.number);
    }
    return 1;
}
```

## Take the first notification

The call in `start` copies two strings into the context queue. The suffix Async means delivery happens later. It does not create a thread. Our producer runs during initialization. A worker could also post to the live context token without entering ActionScript.

Here the idle VM owner uses [poll_status](../../flashVM/doc/FVM_FRE_CONTEXT_POLL_STATUS.md). On success, `event` owns both strings. A second poll on this empty queue would return `FVM_NOT_FOUND`. The short circuit in the condition avoids reading uninitialized memory after a failed poll.

For an AS3 listener, use [dispatch_status](../../flashVM/doc/FVM_FRE_CONTEXT_DISPATCH_STATUS.md) with a compatible AVM2 EventDispatcher **in place of** this poll. Both operations remove one event. See [delivery rules](fre-c-api-status.md).

## If a listener throws

In the [AVM2 delivery test](../../flashVM/tests/fre_status_avm2.cpp) the queue holds A and B. The listener saves A, then throws it. The host sees `FVM_EXCEPTION`, reads the thrown value with [fvm_exception_get](../../flashVM/include/flashvm/exception.h#L66), handles it and calls [fvm_exception_clear](../../flashVM/include/flashvm/exception.h#L74). The listener's write survives garbage collection. Poll now returns B and a further dispatch gives `FVM_NOT_FOUND`. Retrying A manually could duplicate a side effect. A rejected target leaves A waiting.

## Check both levels of the call

The [invoke interface](../../flashVM/include/flashvm/function.h) receives a null receiver, one argument and a separate output. `FVM_OK` means the call completed. The callback could still have returned null. Check the type before comparing the number.

Try changing the second increment to −5 and the second expected total to 2. Change only the increment and the test should fail. Restore the original values for the last lesson. The [AVM2 test](../../flashVM/tests/fre_context.cpp) shows how a script calls the borrowed Function.

[Previous](fre-c-state.md) · [Next](fre-c-dispose.md)
