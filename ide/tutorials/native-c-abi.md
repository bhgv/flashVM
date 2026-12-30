# C 4. Check the API table

[Русский](native-c-abi.ru.md)

A host can supply an extension with a table of C function pointers. The extension must know which operations occupy which slots and how the public types are laid out. These are separate checks. We will request the first table inside our host and use one entry to install the existing stack callback.

![A size and two versions select a compatible table. The first table contains stack registration.](images/native-c-abi.svg)

## 1. Change only install

In `main.c` replace `install` with this implementation. The `native_api.h` include from lesson 1 supplies the type, size constants and function declarations.

```c
/* EN: Register through a checked local v1 table for vm.
 * RU: Зарегистрировать функцию в vm через проверенную таблицу v1. */
static FVM_Result install(FVM_Context *vm)
{
    FVM_NativeApiV1 api;
    FVM_Result rc;
    api.struct_size = sizeof(api);
    rc = fvm_native_api_query(FVM_NATIVE_API_VERSION_1,
                              FVM_ABI_VERSION, &api);
    if (rc != FVM_OK)
    {
        return rc;
    }
    return api.stack_register_cfunction_bytes(vm, "scale",
        sizeof("scale") - 1, scale, NULL);
}
```

`struct_size` describes the writable storage in this compilation. `FVM_NATIVE_API_VERSION_1` selects a fixed table layout. `FVM_ABI_VERSION` states which VM interface the headers expect. Use the constants from the headers that compiled your code. Do not copy a numeric version from a different build.

The query fills the local table on success. Its `stack_register_cfunction_bytes` entry takes the length of the name in bytes. Subtract the C terminator from `sizeof("scale")`. When `install` returns, the table can go out of scope. The VM saved the callback address, so the code that implements it must stay loaded.

## 2. Try incompatible sizes

Run `cmake --build . --target native-lesson` and `./native-lesson` from `native-lab/build`. Expect 42. For a negative test set `api.struct_size = 0;`, rebuild and run again. The query returns FVM_INVALID_ARGUMENT before registration. The program exits with 1. Restore `sizeof(api)` and rerun. A mismatched core ABI or table version yields FVM_UNSUPPORTED. On every failure, stop before dereferencing any entry.

## 3. Decide who may unload code

This host still links FlashVM directly. The callback still uses ordinary stack functions. Querying the table alone neither loads a library nor creates an unloadable registration. In v2 a lease allows revocation. In v3 several leases can be revoked together. Next the loader will supply v3 to a separate library and track its registrations for us.

[Back · Object](native-c-table.md) · [Next · Shared library](native-c-module.md) · [API · Query](../../flashVM/doc/FVM_NATIVE_API_QUERY.md) · [API · Leases](../../flashVM/doc/FVM_NATIVE_LEASE_CREATE.md) · [Table](../../flashVM/include/flashvm/native_api.h) · [Implementation](../../flashVM/src/capi/native_api.c) · [Sample](../../flashVM/examples/extending/native_api/main.c)
