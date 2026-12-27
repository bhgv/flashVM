# Inspect PBJ record boundaries in C90

[Русский](README.ru.md) · [Guide](../../../doc/PBJ_RECORDS.md) · [Source](main.c)

Use the native decoder to inspect a Pixel Bender byte stream before binding it
to a future Shader. The tutorial constructs a counted name and a version
record directly in memory. This is a header-only structural fixture, **not**
a runnable shader. No external file, GPU, font SDK or AS compiler is required.

## Build and run

From the repository root, using the existing minimal profile:

```sh
mkdir -p build-pbj
(cd build-pbj && cmake ../flashVM -DFVM_DEFS_FILE="$PWD/../flashVM/cmake/profiles/minimal-jit.defs" -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=ON)
cmake --build build-pbj --target flashvm_examples_embedding_pbj_records_main
./build-pbj/flashvm_examples_embedding_pbj_records_main
```

Expected stdout: `PBJ: 2 records, first name demo`. This example works with
the same static library regardless of the runtime execution mode.

## Steps and ownership

1. Write the NAME opcode, little-endian 16-bit length and four name bytes.
   Unlike a C string, the counted name needs no NUL.
2. Write the VERSION opcode and a little-endian 32-bit value. Advance the byte
   cursor only after generating the fields.
3. [fvm_pbj_open](../../../doc/FVM_PBJ_OPEN.md) copies exactly those bytes and
   returns an owned directory. An error leaves the output unchanged;
   the diagnostic byte offset identifies the structural rejection.
4. [fvm_pbj_record_count](../../../doc/FVM_PBJ_RECORD_COUNT.md) reads the count
   without allocating; [fvm_pbj_record](../../../doc/FVM_PBJ_RECORD.md) queries
   the first record into a borrowed view. Print it with a precision, not an
   assumption about NUL termination.
5. [fvm_pbj_close](../../../doc/FVM_PBJ_CLOSE.md) frees the owner on every
   post-open exit. No borrowed view can be used after that call.

The source comments explain the individual fields and cleanup paths. The
[native regression](../../../tests/pbj_records.c) covers malformed lengths,
unknown opcodes, control nesting and allocation limits. No shader execution,
GPU or historical Player acceptance is inferred from this example.

The last check intentionally removes one version byte: [fvm_pbj_open_diagnostic](../../../include/flashvm/pbj.h#L88) reports [FVM_PBJ_OPEN_TRUNCATED](../../../include/flashvm/pbj.h#L78) at byte 7, without publishing an object. [API](../../../doc/FVM_PBJ_OPEN_DIAGNOSTIC.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_pbj_close` | function | [include/flashvm/pbj.h:134](../../../include/flashvm/pbj.h#L134) |
| `fvm_pbj_open` | function | [include/flashvm/pbj.h:70](../../../include/flashvm/pbj.h#L70) |
| `fvm_pbj_open_diagnostic` | function | [include/flashvm/pbj.h:88](../../../include/flashvm/pbj.h#L88) |
| `FVM_PBJ_OPEN_TRUNCATED` | enum constant | [include/flashvm/pbj.h:78](../../../include/flashvm/pbj.h#L78) |
| `fvm_pbj_record` | function | [include/flashvm/pbj.h:148](../../../include/flashvm/pbj.h#L148) |
| `fvm_pbj_record_count` | function | [include/flashvm/pbj.h:140](../../../include/flashvm/pbj.h#L140) |
<!-- source-links:end -->
