# fvm_pbj_parameter_info

[English](FVM_PBJ_PARAMETER_INFO.md) · [Метаданные PBJ](PBJ_INFO.ru.md) · [Туториал](../examples/embedding/pbj_info/README.ru.md)

Заголовок: [flashvm/pbj_info.h](../include/flashvm/pbj_info.h). Библиотека: flashvm. C90 / C++98; с версии 0.2586.

```c
FVM_Result fvm_pbj_parameter_info(const FVM_Pbj *program,
                                 size_t record_index,
                                 FVM_PbjParameterInfo *out);
```

Прочитать объявление живого каталога как FVM_PbjParameterInfo. **program:** заимствованный живой неизменяемый дескриптор [fvm_pbj_open](FVM_PBJ_OPEN.ru.md). **record_index:** индекс каталога с нуля, не открытый индекс AS. **out:** обязательное отдельное записываемое место. Возвращает FVM_OK для регистра/текстуры, FVM_NOT_FOUND для другой записи/отсутствия индекса, FVM_INVALID_ARGUMENT при NULL program/out. При ошибке out неизменен. Тип, банк, маска сохраняют семантику формата, не гарантию исполнимости. Байты имени заимствованы до закрытия, числа скопированы. Нет выделения, I/O, callbacks или VM/GC roots; допускаются параллельные чтения живого владельца.
