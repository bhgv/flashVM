# fvm_avm1_external_invoke

[Русский](FVM_AVM1_EXTERNAL_INVOKE.ru.md) · [AVM1](AVM1_HOST_SERVICES.md)

```c
FVM_Result fvm_avm1_external_invoke(FVM_Context *context, const char *name, unsigned int argc, const FVM_Value *args, FVM_Value *out);
```

Call a previously authorized script function on context's owner thread. Supply a terminated name, the argument count and borrowed arguments, and a writable result slot. The result uses the ordinary VM function ownership rules. Pin or root managed values before keeping them across collection.

An unknown or cleared name returns [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49). Invalid arguments return [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47). Script results and exceptions follow the ordinary VM function call.

[C ABI](../include/flashvm/avm1_external.h) · [Source / Исходник](../src/standard/external_interface.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_external_invoke` | function | [include/flashvm/avm1_external.h:44](../include/flashvm/avm1_external.h#L44) |
| `FVM_Context` | struct | [src/core/runtime.hpp:343](../src/core/runtime.hpp#L343) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_Value` | struct | [include/flashvm/value.h:26](../include/flashvm/value.h#L26) |
<!-- source-links:end -->
