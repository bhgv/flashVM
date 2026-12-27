# fvm_pbj_metadata_info

[English](FVM_PBJ_METADATA_INFO.md) · [Метаданные PBJ](PBJ_INFO.ru.md) · [Туториал](../examples/embedding/pbj_info/README.ru.md)

Заголовок: [flashvm/pbj_info.h](../include/flashvm/pbj_info.h). Библиотека: flashvm. C90 / C++98; с версии 0.2586.

```c
FVM_Result fvm_pbj_metadata_info(const FVM_Pbj *program,
                                size_t record_index,
                                FVM_PbjMetadataInfo *out);
```

Прочитать метаданные record_index с нуля из заимствованного живого program. **out:** обязательная отдельная [FVM_PbjMetadataInfo](../include/flashvm/pbj_info.h#L102). При [FVM_OK](../include/flashvm/flashvm.h#L44) owner_record указывает объявление или [FVM_PBJ_NO_OWNER](../include/flashvm/pbj.h#L19); key — заимствованные байты с длиной. type выбирает активный член union: float_bits для float/матриц, integers для int/bool, string для строки. cell_count — числовые ячейки (ноль для строки). Биты float и знаковые целые скопированы, ключ/текст заимствованы до закрытия. Возврат [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) для другой/отсутствующей записи, [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) для NULL или неверного размера значения, [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) для неизвестного типа. При ошибке out неизменен. Нет выделения, callbacks, I/O или общего изменяемого состояния. Без преобразований AS/политики значения по умолчанию.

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
| `fvm_pbj_metadata_info` | function | [include/flashvm/pbj_info.h:142](../include/flashvm/pbj_info.h#L142) |
| `FVM_PBJ_NO_OWNER` | macro / define | [include/flashvm/pbj.h:19](../include/flashvm/pbj.h#L19) |
| `FVM_PbjMetadataInfo` | struct | [include/flashvm/pbj_info.h:102](../include/flashvm/pbj_info.h#L102) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
