# fvm_pbj_type_name

[English](FVM_PBJ_TYPE_NAME.md) · [Метаданные PBJ](PBJ_INFO.ru.md) · [Туториал](../examples/embedding/pbj_info/README.ru.md)

Заголовок: [flashvm/pbj_info.h](../include/flashvm/pbj_info.h). Библиотека: flashvm. C90 / C++98; с версии 0.2586.

```c
const char *fvm_pbj_type_name(FVM_PbjType type);
```

Вернуть постоянное имя type с NUL. Имена: float, float2/3/4, matrix2x2/3x3/4x4, int/int2/3/4, bool/bool2/3/4 и string (только метаданные). NONE/неизвестный тип возвращает NULL. Результат принадлежит статической памяти, не менять и не освобождать. Нет выделения, I/O и синхронизации; параллельные вызовы независимы.
