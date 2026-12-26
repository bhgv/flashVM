# fvm_pbj_metadata_info

[English](FVM_PBJ_METADATA_INFO.md) · [Метаданные PBJ](PBJ_INFO.ru.md) · [Туториал](../examples/embedding/pbj_info/README.ru.md)

Заголовок: [flashvm/pbj_info.h](../include/flashvm/pbj_info.h). Библиотека: flashvm. C90 / C++98; с версии 0.2586.

```c
FVM_Result fvm_pbj_metadata_info(const FVM_Pbj *program,
                                size_t record_index,
                                FVM_PbjMetadataInfo *out);
```

Прочитать метаданные record_index с нуля из заимствованного живого program. **out:** обязательная отдельная FVM_PbjMetadataInfo. При FVM_OK owner_record указывает объявление или FVM_PBJ_NO_OWNER; key — заимствованные байты с длиной. type выбирает активный член union: float_bits для float/матриц, integers для int/bool, string для строки. cell_count — числовые ячейки (ноль для строки). Биты float и знаковые целые скопированы, ключ/текст заимствованы до закрытия. Возврат FVM_NOT_FOUND для другой/отсутствующей записи, FVM_INVALID_ARGUMENT для NULL или неверного размера значения, FVM_UNSUPPORTED для неизвестного типа. При ошибке out неизменен. Нет выделения, callbacks, I/O или общего изменяемого состояния. Без преобразований AS/политики значения по умолчанию.
