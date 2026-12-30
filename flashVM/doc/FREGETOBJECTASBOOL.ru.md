# FREGetObjectAsBool

[English](FREGETOBJECTASBOOL.md) · [Адаптер FRE](FRE_ADAPTER.ru.md) · [Создание Boolean](FRENEWOBJECTFROMBOOL.ru.md)

Прочитать аргумент Boolean в доверенном нативном обработчике. Число 1
и строка "true" не проходят проверку типа.

```c
#include "flashvm/fre_values.h"

FREResult FREGetObjectAsBool(FREObject object, uint32_t *value);
```

Линковка с `flashvm`. При синхронном вызове функция заимствует `object`
у текущего обработчика. В `value` передайте ненулевой указатель на записываемое
беззнаковое 32-битное целое. При `FRE_OK` для false записывается 0, для true —
1. Эту копию можно сохранить после возврата из обработчика. Срок действия
дескриптора ограничен вызовом.

При ошибке выход не меняется. Если в этом потоке нет активного вызова,
возвращается `FRE_WRONG_THREAD`. Нулевой указатель на результат даёт
`FRE_INVALID_ARGUMENT`, ненулевой дескриптор вне текущего вызова —
`FRE_INVALID_OBJECT`. Для null и других значений, не имеющих типа Boolean,
возвращается `FRE_TYPE_MISMATCH`.

Пока в этом потоке [захвачен ByteArray](FREACQUIREBYTEARRAY.ru.md),
функция возвращает `FRE_ILLEGAL_STATE`.

## Пример

Инверсия Boolean для true возвращает false. Если аргумент отсутствует,
неверен или результат не удалось создать, обработчик возвращает null.

```c
uint32_t flag;
FREObject result;
if (argc == 0 || FREGetObjectAsBool(argv[0], &flag) != FRE_OK)
{
    return NULL;
}
if (FRENewObjectFromBool(!flag, &result) != FRE_OK)
{
    return NULL;
}
return result;
```

[Проверка типа](FREGETOBJECTTYPE.ru.md) · [Объявление](../include/flashvm/fre_values.h#L80) · [Реализация](../src/capi/fre_values.cpp)
