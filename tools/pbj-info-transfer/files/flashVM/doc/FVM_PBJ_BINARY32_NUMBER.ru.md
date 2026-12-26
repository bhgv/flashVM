# fvm_pbj_binary32_number

[English](FVM_PBJ_BINARY32_NUMBER.md) · [Метаданные PBJ](PBJ_INFO.ru.md) · [Туториал](../examples/embedding/pbj_info/README.ru.md)

Заголовок: [flashvm/pbj_info.h](../include/flashvm/pbj_info.h). Библиотека: flashvm. C90 / C++98; с версии 0.2586.

```c
FVM_Result fvm_pbj_binary32_number(unsigned long bits, double *out);
```

Декодировать точные конечные биты binary32 (0–0xffffffff) в двоичный double достаточной точности/диапазона для наименьшего субнормального и наибольшего конечного binary32. **bits:** сырое слово формата, не приведённый float. **out:** обязательный записываемый double. FVM_OK публикует конечное значение; FVM_INVALID_ARGUMENT для NULL или слова шире 32 бит; FVM_UNSUPPORTED для NaN, бесконечности или неподходящего хоста. При ошибке выход неизменен. Нет выделения, I/O или общего состояния. Сырые слова NaN/Inf доступны через [fvm_pbj_metadata_info](FVM_PBJ_METADATA_INFO.ru.md); это не преобразование чисел AS.
