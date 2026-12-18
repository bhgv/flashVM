# fvm_input_dispatch_text

[Русский](FVM_INPUT_DISPATCH_TEXT.ru.md) · [Text input](INPUT_TEXT.md)

Both functions are declared in `flashvm/input.h` and provided by the FlashVM C89 library.

`fvm_input_dispatch_text(context, bytes, size)` borrows exactly `size` bytes
for one synchronous call. The byte count excludes a terminator. A null
pointer is valid with size zero. The input limit is 16,384 bytes per call.
The field replaces its selection and advances the caret at Unicode scalar
boundaries, subject to `maxChars`. It admits line breaks in multiline mode.
Selection indices are in UTF-16 units. A committed change sends `onChanged`
to the field and the captured listener list. For an AS3 field, `textInput`
allows listeners to prevent insertion, and `change` follows a published edit.

A missing input focus, empty input or a commit that accepts zero scalars
returns [`FVM_OK`](../include/flashvm/flashvm.h#L44). Malformed UTF-8, recursive scene dispatch and calls
during GC or teardown return [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47). Layout, allocation and
callback errors propagate. When a callback fails after publication, the
edited text remains. Call the composition API to deliver the reading string
and its final candidate. [Composition input](FVM_INPUT_DISPATCH_COMPOSITION.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_input_dispatch_text` | function | [include/flashvm/input.h:111](../include/flashvm/input.h#L111) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
<!-- source-links:end -->
