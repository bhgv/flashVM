# fvm_pbj_parameter_info

[English](FVM_PBJ_PARAMETER_INFO.md) · [Метаданные PBJ](PBJ_INFO.ru.md) · [Туториал](../examples/embedding/pbj_info/README.ru.md)

Заголовок: [flashvm/pbj_info.h](../include/flashvm/pbj_info.h). Библиотека: flashvm. C90 / C++98; с версии 0.2586.

```c
FVM_Result fvm_pbj_parameter_info(const FVM_Pbj *program,
                                 size_t record_index,
                                 FVM_PbjParameterInfo *out);
```

Прочитать объявление живого каталога как [FVM_PbjParameterInfo](../include/flashvm/pbj_info.h#L60). **program:** заимствованный живой неизменяемый дескриптор [fvm_pbj_open](FVM_PBJ_OPEN.ru.md). **record_index:** индекс каталога с нуля, не открытый индекс AS. **out:** обязательное отдельное записываемое место. Возвращает [FVM_OK](../include/flashvm/flashvm.h#L44) для регистра/текстуры, [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) для другой записи/отсутствия индекса, [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) при NULL program/out. При ошибке out неизменен. Тип, банк, маска сохраняют семантику формата, не гарантию исполнимости. Байты имени заимствованы до закрытия, числа скопированы. Нет выделения, I/O, callbacks или VM/GC roots; допускаются параллельные чтения живого владельца.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Pbj` | struct | [src/capi/pbj_private.h:15](../src/capi/pbj_private.h#L15) |
| `fvm_pbj_open` | function | [include/flashvm/pbj.h:70](../include/flashvm/pbj.h#L70) |
| `fvm_pbj_parameter_info` | function | [include/flashvm/pbj_info.h:119](../include/flashvm/pbj_info.h#L119) |
| `FVM_PbjParameterInfo` | struct | [include/flashvm/pbj_info.h:60](../include/flashvm/pbj_info.h#L60) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
