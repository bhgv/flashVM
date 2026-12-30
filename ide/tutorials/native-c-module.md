# C 5. Build a loadable module

[Русский](native-c-module.ru.md)

The calculation works. Now we want to replace its library without rebuilding a movie or leaving a stale C address in a button. This is the boundary between the built-in stack API and the local module loader. Keep the arithmetic and change the calling convention explicitly.

![The module exports a descriptor for scale. The host supplies v3, which contains v2 and v1.](images/native-c-module.svg)

## 1. Supply an export

Create `native-lab/module.c`. Compile as C with the same target architecture and public headers as the host. A module descriptor expects an FVM_NativeFunction. Never cast the stack callback to that type. The arguments now start at `args[0]`. Success writes a value through `out` and returns FVM_OK.

```c
/* Copyright (c) 2026 bhgv
 * EN: Trusted scale module. RU: Доверенный модуль scale.
 */
#include "flashvm/native_module.h"


/* EN: Read two values, write out via the host table in data.
 * RU: Прочитать два значения, записать out через таблицу хоста в data. */
static FVM_Result scale(FVM_Context *vm, FVM_Object *receiver,
    unsigned argc, const FVM_Value *args, FVM_Value *out, void *data)
{
    const FVM_NativeModuleCallV1 *call = (const FVM_NativeModuleCallV1 *)data;
    (void)vm;
    (void)receiver;
    if (!call || !call->api || argc != 2 || !args || !out ||
        args[0].type != FVM_VALUE_NUMBER || args[1].type != FVM_VALUE_NUMBER)
    {
        return FVM_INVALID_ARGUMENT;
    }
    call->api->v2.v1.value_number(out, args[0].number * args[1].number);
    return FVM_OK;
}


static const FVM_NativeModuleExportV1 exports[] = {
    {"scale", sizeof("scale") - 1, scale}
};

FVM_NATIVE_MODULE_PUBLIC const FVM_NativeModuleDescriptorV1
flashvm_native_module_v1 = {
    sizeof(FVM_NativeModuleDescriptorV1),
    FVM_NATIVE_MODULE_VERSION_1, FVM_ABI_VERSION,
    FVM_NATIVE_API_VERSION_3, sizeof(exports) / sizeof(exports[0]), exports
};
```

The loader supplies `data`. It points to a record with the host API and an optional application pointer in `call->userdata`. We use only the table. The multiplication needs neither the context nor the receiving object. Checking the count before indexing protects calls with missing arguments.

The first version of the table contains `value_number`. Follow `v2.v1` within v3 to reach it. This keeps the library independent of direct VM symbols. The immutable export array pairs a counted name with its callback. The single public data symbol must be spelled `flashvm_native_module_v1`. Its descriptor identifies the structure size, descriptor version, core ABI, requested table version and export array with its count.

## 2. Build the library on Linux

Open a terminal at the repository root. Keep the build directory from lesson 1. The first command produces position-independent code in a shared object. The second lists the defined dynamic symbols.

```sh
cc -std=c89 -fPIC -shared -IflashVM/include \
  native-lab/module.c -o native-lab/build/scale.so
nm -D --defined-only native-lab/build/scale.so
```

**Checkpoint.** Find `flashvm_native_module_v1`. The callback itself is static. A missing descriptor suggests an export visibility or spelling problem. Seeing this symbol only confirms that it exists. In the next lesson the loader will check the descriptor and the caller will verify the result.

**Trust boundary.** Use only your own trusted library and dependencies. Library initialization can execute as soon as the OS opens the file, before any descriptor check. Never accept a library path directly from a SWF. For an AIR package with an extension ID and named functions, use the [FRE course](fre-c-start.md).

[Back · Table](native-c-abi.md) · [Next · Close safely](native-c-lifetime.md) · [API · Open](native-c-api-module.md) · [Module declarations](../../flashVM/include/flashvm/native_module.h) · [Nested tables](../../flashVM/include/flashvm/native_lease.h) · [Button module](../../flashVM/examples/embedding/lease_button/module.c)
