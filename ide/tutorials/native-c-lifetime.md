# C 6. Call a saved Function after close

[Русский](native-c-lifetime.ru.md)

We need two independent guarantees. The host must keep its saved Function alive while using it. The loader must prevent that Function from entering library code after close. Exercise both rules in one test by running a collection between close and the second call.

![The pin keeps a Function alive across GC. Closing the module revokes its target.](images/native-c-lifetime.svg)

## 1. Save a private Function

Create `native-lab/client.c` beside `module.c`. Before starting, make sure your trusted `scale.so` from lesson 5 exists in `native-lab/build`.

```c
/* Copyright (c) 2026 bhgv
 * [GC:] EN: Test a trusted library. RU: Проверить доверенную библиотеку.
 */
#include "flashvm/native_module.h"
#include <stdio.h>
#include <string.h>


/* [GC:] EN: Test and close *module in vm. Leave a failed close for main.
 * RU: Проверить и закрыть *module в vm. При отказе закрытие повторит main. */
static int run(FVM_Context *vm, FVM_NativeModule *module[])
{
    FVM_Object *fn;
    FVM_Value args[2];
    FVM_Value out;
    const char *name;
    size_t size;
    int ok;
    if (fvm_native_module_export_name(*module, 0, &name, &size) != FVM_OK ||
        size != sizeof("scale") - 1 || memcmp(name, "scale", size) ||
        fvm_native_module_function(*module, 0, NULL, &fn) != FVM_OK ||
        fvm_gc_pin(vm, fn) != FVM_OK)
    {
        return 0;
    }
    fvm_value_number(&args[0], 6);
    fvm_value_number(&args[1], 7);
    ok = fvm_function_invoke(vm, fn, NULL, 2, args, &out) == FVM_OK &&
        out.type == FVM_VALUE_NUMBER && out.number == 42;
    if (fvm_native_module_close(*module) == FVM_OK)
    {
        *module = NULL;
        ok = ok && fvm_gc_collect(vm, NULL) == FVM_OK &&
            fvm_function_invoke(vm, fn, NULL, 2, args, &out) == FVM_NOT_FOUND;
    }
    else
    {
        ok = 0;
    }
    return fvm_gc_unpin(vm, fn) == FVM_OK && ok;
}


/* EN: Supply one absolute path. Exit zero only after both checks.
 * RU: Передать один абсолютный путь. Ноль означает успех обеих проверок. */
int main(int argc, char *argv[])
{
    FVM_Config cfg;
    FVM_Runtime *rt = NULL;
    FVM_Context *vm = NULL;
    FVM_NativeModule *module = NULL;
    int ok = 0;
    if (argc != 2 || fvm_config_init(&cfg) != FVM_OK ||
        fvm_runtime_create(&cfg, &rt) != FVM_OK)
    {
        return 1;
    }
    if (fvm_context_create(rt, &vm) == FVM_OK)
    {
        if (fvm_native_module_open(vm, argv[1], NULL, &module) == FVM_OK)
        {
            ok = run(vm, &module);
        }
        fvm_context_destroy(vm);
    }
    if (module && fvm_native_module_close(module) != FVM_OK)
    {
        fputs("close failed\n", stderr);
    }
    fvm_runtime_destroy(rt);
    puts(ok ? "42 -> FVM_NOT_FOUND" : "FAILED");
    return ok ? 0 : 1;
}
```

**Find the right export.** The host opens the path supplied on its command line. In this lab the user chooses the trusted file. A production host must enforce its own approval policy before calling open. The first export has index zero. Compare its byte count before `memcmp` because the borrowed name need not end in a zero byte.

**Keep the Function.** Passing NULL as capture creates a private Function with no extra object to retain. No global called scale is installed. Pin the Function immediately. Passing NULL as receiver to invoke is appropriate for this calculation. Verify both the type and the numeric answer.

**Remove the target.** A successful close consumes the handle. Clear the caller's slot so cleanup cannot close it twice. Force collection and call the still-pinned Function with the same arguments. Expect FVM_NOT_FOUND. Always unpin after a successful pin, including when a check fails. The C variable must not be used again once its protection is gone.

On an early exit the host still owns any open handle. The cleanup path destroys the context and closes the detached handle on the same thread. A failed close is reported. In a long-running host retain that handle for retry and keep application state alive. Never request unload from the running callback.

## 2. Run from the repository root

```sh
cd native-lab/build
cmake -DLESSON=client.c ..
cmake --build . --target native-lesson
./native-lesson "$PWD/scale.so"
```

**Checkpoint.** Expect `42 -> FVM_NOT_FOUND`. Try `./native-lesson ./scale.so`. A relative path must fail. To return to the original host, run `cmake -DLESSON=main.c ..` and rebuild.

## 3. Connect an AS3 button

Open [One AS3 button](external-functions.md). Instead of invoking the Function immediately, its host passes it to setHandler. That button supplies one argument, 41. Its sample C provider adds 100. Our two-argument scale deliberately rejects a one-argument call. To plug it into the same button, first write a one-argument adapter with a fixed factor. The DisVM provider can then replace the C handler without changing the button.

[Back · Library](native-c-module.md) · [API · Module](native-c-api-module.md) · [API · Function](../../flashVM/doc/FVM_NATIVE_MODULE_FUNCTION.md) · [Pinning](../../flashVM/doc/GC_NATIVE_ROOTS.md) · [Button sources](../../flashVM/examples/embedding/lease_button/README.md) · [Loader](../../flashVM/src/capi/native_module.cpp)
