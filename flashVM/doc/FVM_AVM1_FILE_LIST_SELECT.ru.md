# fvm_avm1_file_list_select

[English](FVM_AVM1_FILE_LIST_SELECT.md) · [AVM1](AVM1_HOST_SERVICES.ru.md)

```c
FVM_Result fvm_avm1_file_list_select(FVM_Context *context, FVM_Object *list, unsigned long serial, const FVM_AVM1FileSelection *entries, unsigned int count);
```

Передаёт результат множественного выбора закреплённому FileReferenceList в потоке-владельце контекста. Передайте заимствованный массив из count элементов и serial запроса [FVM_AVM1_FILE_BROWSE_LIST](../include/flashvm/avm1_file_reference.h#L17). Для каждого элемента укажите метку выбора и необязательные метаданные. Для отмены передайте null и ноль. Контекст и список должны существовать до конца доставки события.

VM создаёт весь Array до публикации fileList и вызова onSelect. Ошибочные элементы сохраняют старый результат и активный запрос. Отмена сохраняет прежний список и вызывает onCancel. Устаревший запрос даёт [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49). Неверный получатель, размер или вызов из обработчика запроса хоста даёт [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47).

[C ABI](../include/flashvm/avm1_file_reference.h) · [Source / Исходник](../src/standard/file_reference_list.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AVM1_FILE_BROWSE_LIST` | macro / define | [include/flashvm/avm1_file_reference.h:17](../include/flashvm/avm1_file_reference.h#L17) |
| `fvm_avm1_file_list_select` | function | [include/flashvm/avm1_file_reference.h:113](../include/flashvm/avm1_file_reference.h#L113) |
| `FVM_AVM1FileSelection` | struct | [include/flashvm/avm1_file_reference.h:64](../include/flashvm/avm1_file_reference.h#L64) |
| `FVM_Context` | struct | [src/core/runtime.hpp:352](../src/core/runtime.hpp#L352) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:217](../src/core/runtime.hpp#L217) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
