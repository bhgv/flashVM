# Read a PBJ parameter and default metadata

[Русский](README.ru.md) · [Guide](../../../doc/PBJ_INFO.md) · [Source](main.c)

The tutorial constructs an input declaration named gain and its float
defaultValue metadata directly in memory. It is not a runnable shader;
the goal is to inspect the same typed descriptors the ShaderData
adapter uses. No SDK, external PBJ, GPU or AS compiler required.

```sh
mkdir -p build-pbj
(cd build-pbj && cmake ../flashVM -DFVM_DEFS_FILE="$PWD/../flashVM/cmake/profiles/minimal-jit.defs" -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=ON)
cmake --build build-pbj --target flashvm_examples_embedding_pbj_info_main
./build-pbj/flashvm_examples_embedding_pbj_info_main
```

Expected stdout:

```text
PBJ gain:float default=2.0
PBJ last output: last (r3)
```

## Steps

1. Write a scalar input register declaration with R mask, followed by
   META2 with key defaultValue and binary32 2.0. Comments explain the
   actual wire fields and byte order.
2. [fvm_pbj_open](../../../doc/FVM_PBJ_OPEN.md) copies and structurally
   checks the bytes.
3. [fvm_pbj_parameter_info](../../../doc/FVM_PBJ_PARAMETER_INFO.md)
   reads the declaration by record index. The name borrows the program.
4. [fvm_pbj_metadata_info](../../../doc/FVM_PBJ_METADATA_INFO.md)
   reads owner_record, type, count and exact numeric bits. Check the
   type and count before interpreting the active union member.
5. [fvm_pbj_binary32_number](../../../doc/FVM_PBJ_BINARY32_NUMBER.md)
   converts the finite value; [fvm_pbj_type_name](../../../doc/FVM_PBJ_TYPE_NAME.md)
   returns a static name. Print the counted parameter name.
6. Append two distinct output declarations to the source buffer before opening.
   [fvm_pbj_last_output](../../../doc/FVM_PBJ_LAST_OUTPUT.md) returns register 3
   because its record is last, even though the previous declaration uses 9.
7. [fvm_pbj_close](../../../doc/FVM_PBJ_CLOSE.md) releases the owning
   directory on all post-open exits. Borrowed names expire; numeric copies
   and static type names do not.

The example does not automatically initialize any execution register.
That policy belongs to the separate ShaderData/ShaderJob adapter.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_pbj_binary32_number` | function | [include/flashvm/pbj_info.h:160](../../../include/flashvm/pbj_info.h#L160) |
| `fvm_pbj_close` | function | [include/flashvm/pbj.h:134](../../../include/flashvm/pbj.h#L134) |
| `fvm_pbj_last_output` | function | [include/flashvm/pbj_info.h:133](../../../include/flashvm/pbj_info.h#L133) |
| `fvm_pbj_metadata_info` | function | [include/flashvm/pbj_info.h:142](../../../include/flashvm/pbj_info.h#L142) |
| `fvm_pbj_open` | function | [include/flashvm/pbj.h:70](../../../include/flashvm/pbj.h#L70) |
| `fvm_pbj_parameter_info` | function | [include/flashvm/pbj_info.h:119](../../../include/flashvm/pbj_info.h#L119) |
| `fvm_pbj_type_name` | function | [include/flashvm/pbj_info.h:150](../../../include/flashvm/pbj_info.h#L150) |
<!-- source-links:end -->
