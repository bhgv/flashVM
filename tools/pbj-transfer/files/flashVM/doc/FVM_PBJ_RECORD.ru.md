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
| out | Обязательная записываемая FVM_PbjRecord. При успехе offset и size в байтах, opcode — код формата, bytes включает код; name и name_size — необязательное сырое представление байтов (не обязательно с NUL); owner_record — последний параметр для метаданных или FVM_PBJ_NO_OWNER. |

**Результат:** FVM_OK, FVM_INVALID_ARGUMENT при NULL program/out, FVM_NOT_FOUND при неверном индексе. При ошибке выход не меняется. Без выделений/обратных вызовов; допускаются параллельные чтения до уничтожения владельца. Заимствованные указатели не освобождать, не менять и не читать после [fvm_pbj_close](FVM_PBJ_CLOSE.ru.md). См. [пример](../examples/embedding/pbj_records/README.ru.md).
