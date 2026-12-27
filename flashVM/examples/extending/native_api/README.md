# A local callback through a negotiated C function table

[Русский](README.ru.md) · [Concept](../../../doc/NATIVE_API.md) · [All examples](../../README.md)

This C89 example simulates a trusted native component using addresses
supplied by its FlashVM host. It does not dynamically load a module or
simulate a remote context.

## Build and run

Enable FVM_BUILD_EXAMPLES in a normal FlashVM CMake build (3.10 compatible).
From the configured build directory:

```sh
cmake --build . --target flashvm_examples_extending_native_api_main
./flashvm_examples_extending_native_api_main
```

Expected output:

```text
Native ABI v1: twice(21) = 42
```

## Steps

1. Initialize the table size and query v1 for the compiled core ABI.
2. Create the ordinary runtime and context using their existing host API.
3. Register a callback through the table and pass one Number.
4. Check the returned type and value, then destroy the context before the
   runtime. The callback has no userdata; a real rooted callback must
   retain the capture until all callable references are gone.

[main.c](main.c) describes each action, including cleanup. Read
[fvm_native_api_query](../../../doc/FVM_NATIVE_API_QUERY.md),
[callback contracts](../../../doc/EXTENDING_API.md) and
[Lua-inspired stack contract](../../../doc/LUA_STYLE_API.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_native_api_query` | function | [include/flashvm/native_api.h:86](../../../include/flashvm/native_api.h#L86) |
<!-- source-links:end -->
