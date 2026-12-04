# fvm_avm1_file_select

[English](FVM_AVM1_FILE_SELECT.md) · [AVM1](AVM1_HOST_SERVICES.ru.md)

```c
FVM_Result fvm_avm1_file_select(FVM_Context *context, FVM_Object *file, unsigned long serial, const FVM_AVM1FileSelection *entry);
```

Передаёт выбранный файл с необязательными датами создания и изменения и кодом creator. Получатель — закреплённый FileReference текущего контекста. После возврата из обработчика диалога передайте ненулевой номер запроса и заимствованную запись. Даты считаются в миллисекундах UTC с 1970 года. Установите флаг для каждой передаваемой даты. Метка хоста идентифицирует файл при последующей отправке.

[FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) означает устаревший serial, [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) — ошибочные данные или получателя. Принятый выбор обновляет метаданные до вызова onSelect. Хост владеет меткой и снимает удержание объекта, когда дальнейшие события не требуются.

[C ABI](../include/flashvm/avm1_file_reference.h) · [Source / Исходник](../src/standard/file_reference.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_file_select` | function | [include/flashvm/avm1_file_reference.h:104](../include/flashvm/avm1_file_reference.h#L104) |
| `FVM_AVM1FileSelection` | struct | [include/flashvm/avm1_file_reference.h:64](../include/flashvm/avm1_file_reference.h#L64) |
| `FVM_Context` | struct | [src/core/runtime.hpp:343](../src/core/runtime.hpp#L343) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:208](../src/core/runtime.hpp#L208) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
