# fvm_pbj_record

[English](FVM_PBJ_RECORD.md) · [Декодер PBJ](PBJ_RECORDS.ru.md)

Заголовок: [flashvm/pbj.h](../include/flashvm/pbj.h). Библиотека: flashvm. C90 / C++98; с версии 0.2584.

```c
FVM_Result fvm_pbj_record(const FVM_Pbj *program, size_t index,
                         FVM_PbjRecord *out);
```

Копировать элемент каталога, не содержимое записи. Вызывающий сохраняет program живой на всё время использования представления.

| Параметр | Значение |
| --- | --- |
| program | Живой неизменяемый дескриптор [fvm_pbj_open](FVM_PBJ_OPEN.ru.md), заимствованный при вызове и на время жизни представления. |
| index | Индекс с нуля, меньше [fvm_pbj_record_count](FVM_PBJ_RECORD_COUNT.ru.md). |
| out | Обязательная записываемая [FVM_PbjRecord](../include/flashvm/pbj.h#L48). При успехе offset и size в байтах, opcode — код формата, bytes включает код; name и name_size — необязательное сырое представление байтов (не обязательно с NUL); owner_record — последний параметр для метаданных или [FVM_PBJ_NO_OWNER](../include/flashvm/pbj.h#L19). |

**Результат:** [FVM_OK](../include/flashvm/flashvm.h#L44), [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) при NULL program/out, [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) при неверном индексе. При ошибке выход не меняется. Без выделений/обратных вызовов; допускаются параллельные чтения до уничтожения владельца. Заимствованные указатели не освобождать, не менять и не читать после [fvm_pbj_close](FVM_PBJ_CLOSE.ru.md). См. [пример](../examples/embedding/pbj_records/README.ru.md).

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
| `FVM_Pbj` | struct | [src/capi/pbj_private.h:25](../src/capi/pbj_private.h#L25) |
| `fvm_pbj_close` | function | [include/flashvm/pbj.h:134](../include/flashvm/pbj.h#L134) |
| `FVM_PBJ_NO_OWNER` | macro / define | [include/flashvm/pbj.h:19](../include/flashvm/pbj.h#L19) |
| `fvm_pbj_open` | function | [include/flashvm/pbj.h:70](../include/flashvm/pbj.h#L70) |
| `fvm_pbj_record` | function | [include/flashvm/pbj.h:148](../include/flashvm/pbj.h#L148) |
| `fvm_pbj_record_count` | function | [include/flashvm/pbj.h:140](../include/flashvm/pbj.h#L140) |
| `FVM_PbjRecord` | struct | [include/flashvm/pbj.h:48](../include/flashvm/pbj.h#L48) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
