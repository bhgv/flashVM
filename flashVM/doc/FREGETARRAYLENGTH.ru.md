# FREGetArrayLength

**0.3127.** [FRENewObject](FRENEWOBJECT.ru.md#vector) создаёт типизированные векторы. Чтение и запись length и fixed доступны через свойства. При fixed=true длина защищена, существующие элементы можно менять.

[English](FREGETARRAYLENGTH.md) · [FRE](FRE_ADAPTER.ru.md#collections) · [API](API_INDEX.ru.md) · [Tutorial / Урок](../../ide/tutorials/fre-c-array.ru.md)

```c
#include "flashvm/fre_values.h"
FREResult FREGetArrayLength(FREObject arrayOrVector, uint32_t *length);
```

Прочитать логическое число ячеек локального нативного Array или Vector.
Пропуски Array входят в длину; это не количество занятых ячеек. length —
ненулевой адрес uint32_t, число элементов, не байтов. Выход меняется только
при успехе. Ноль означает пустую коллекцию.

Линковка с flashvm; вызов только в своём активном обработчике. FRE_WRONG_THREAD
вне вызова, FRE_ILLEGAL_STATE при активном захвате ByteArray/BitmapData или
нештатном состоянии, FRE_INVALID_OBJECT для чужого/устаревшего ненулевого
токена, FRE_TYPE_MISMATCH для значения не Array/Vector, FRE_INSUFFICIENT_MEMORY
при отказе памяти. Нулевой адрес обязательного выхода — FRE_INVALID_ARGUMENT.
Успех FRE_OK. Это адаптер исходного C-интерфейса для собственных локальных
коллекций: классы-наследники Array, наследуемые индексные геттеры и произвольные
объекты пока не реализованы. Не сохранять токены между вызовами.

## Пример

Тело зарегистрированного C89 обработчика, возвращает null при отказе.

```c
uint32_t count;
if (argc != 1 || FREGetArrayLength(argv[0], &count) != FRE_OK)
{
    return NULL;
}
{
    FREObject result;
    return FRENewObjectFromUint32(count, &result) == FRE_OK ? result : NULL;
}
```

[FREGetArrayElementAt](FREGETARRAYELEMENTAT.ru.md) · [FRESetArrayLength](FRESETARRAYLENGTH.ru.md) · [FRESetArrayElementAt](FRESETARRAYELEMENTAT.ru.md)

[Declaration / Объявление](../include/flashvm/fre_values.h) · [Implementation / Реализация](../src/capi/fre_collection_calls.cpp) · [Storage / Хранилище](../src/capi/fre_collections.cpp) · [Tests / Проверки](../tests/fre_collections.cpp)
