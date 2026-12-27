# fvm_pbj_binary32_number

[English](FVM_PBJ_BINARY32_NUMBER.md) · [Метаданные PBJ](PBJ_INFO.ru.md) · [Туториал](../examples/embedding/pbj_info/README.ru.md)

Заголовок: [flashvm/pbj_info.h](../include/flashvm/pbj_info.h). Библиотека: flashvm. C90 / C++98; с версии 0.2586.

```c
FVM_Result fvm_pbj_binary32_number(unsigned long bits, double *out);
```

Декодировать точные конечные биты binary32 (0–0xffffffff) в двоичный double достаточной точности/диапазона для наименьшего субнормального и наибольшего конечного binary32. **bits:** сырое слово формата, не приведённый float. **out:** обязательный записываемый double. [FVM_OK](../include/flashvm/flashvm.h#L44) публикует конечное значение; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) для NULL или слова шире 32 бит; [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) для NaN, бесконечности или неподходящего хоста. При ошибке выход неизменен. Нет выделения, I/O или общего состояния. Сырые слова NaN/Inf доступны через [fvm_pbj_metadata_info](FVM_PBJ_METADATA_INFO.ru.md); это не преобразование чисел AS.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `fvm_pbj_binary32_number` | function | [include/flashvm/pbj_info.h:160](../include/flashvm/pbj_info.h#L160) |
| `fvm_pbj_metadata_info` | function | [include/flashvm/pbj_info.h:142](../include/flashvm/pbj_info.h#L142) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
