# fvm_avm1_file_live_selections

[Русский](FVM_AVM1_FILE_LIVE_SELECTIONS.ru.md) · [Host service guide](AVM1_HOST_SERVICES.md) · [File host binding](FVM_AVM1_SET_FILE_HOST.md)

Include `flashvm/avm1_file_reference.h` and link to FlashVM. A file host can
inspect which of its opaque selection tokens still have a FileReference
after collection. Close native handles for obsolete selections on the owner.

```c
FVM_Result fvm_avm1_file_live_selections(FVM_Context *context,
    const unsigned long *tokens, unsigned char *live, size_t count);
```

Pass the context owning the current file host binding, `count` opaque tokens
and an array of `count` writable status bytes. [`FVM_OK`](../include/flashvm/flashvm.h#L44) sets the corresponding
byte to one when any FileReference in the current host generation carries
that token. A retired token, including zero, gets zero. Both arrays are
borrowed and may be null for a zero count. The function scans managed objects
without collecting or invoking ActionScript. Unreachable objects may appear
until a collection finishes. Call on the context owner at a safe point and
keep the arrays live through return.

[`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) covers a missing context, missing required arrays or a
call during collection, teardown or an active host callback. The function
does not release native files or change the VM's selection state.

[Declaration](../include/flashvm/avm1_file_reference.h) · [Implementation](../src/standard/file_reference.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_file_live_selections` | function | [include/flashvm/avm1_file_reference.h:121](../include/flashvm/avm1_file_reference.h#L121) |
| `FVM_Context` | struct | [src/core/runtime.hpp:345](../src/core/runtime.hpp#L345) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
