# Binary text round trip from C90

[Русский](README.ru.md) · [Concept](../../../doc/BINARY_TEXT.md) · [All examples](../../README.md)

This tutorial transfers an original three-byte payload through a text field
without using a VM context, heap allocation, a filesystem or a network.

## Build and run

From the repository root, using any C90 compiler:

```sh
cc -std=c90 -pedantic-errors -IflashVM/include \
  flashVM/src/capi/binary_text.c flashVM/examples/embedding/binary_text/main.c \
  -o /tmp/fvm-binary-text
/tmp/fvm-binary-text
```

Or enable FVM_BUILD_EXAMPLES in the normal FlashVM CMake build and build
`flashvm_examples_embedding_binary_text_main`. No new dependencies are needed.

Expected output:

```text
Base64: AEH/
Hex: 0041FF
Restored: 3 bytes
```

## Steps

1. Query the exact encoded size with a NULL destination and zero capacity.
2. Write into a sufficient, separate character buffer and print by count,
   not by an assumed NUL terminator.
3. Decode into a separate binary buffer, validate the count and compare all
   bytes, including 0 and 255.
4. Switch to hexadecimal through the same API.

[main.c](main.c) describes each action and its lifetime. See parameters,
errors and ownership: [fvm_binary_text_encode](../../../doc/FVM_BINARY_TEXT_ENCODE.md)
and [fvm_binary_text_decode](../../../doc/FVM_BINARY_TEXT_DECODE.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_binary_text_decode` | function | [include/flashvm/binary_text.h:56](../../../include/flashvm/binary_text.h#L56) |
| `fvm_binary_text_encode` | function | [include/flashvm/binary_text.h:37](../../../include/flashvm/binary_text.h#L37) |
<!-- source-links:end -->
