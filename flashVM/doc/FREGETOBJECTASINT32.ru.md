# FREGetObjectAsInt32

[English](FREGETOBJECTASINT32.md) · [Адаптер FRE](FRE_ADAPTER.ru.md) · [Создание Number из int32_t](FRENEWOBJECTFROMINT32.ru.md)

Прочитать смещение или координату со знаком из аргумента обработчика
в переменную C типа `int32_t`. FlashVM хранит целые числа как
`FRE_TYPE_NUMBER` и проверяет значение перед преобразованием.

```c
#include "flashvm/fre_values.h"

FREResult FREGetObjectAsInt32(FREObject object, int32_t *value);
```

Линковка с `flashvm`. Вызывайте синхронно в потоке обработчика. В `object`
передайте действующий заимствованный дескриптор, в `value` — ненулевой
указатель на переменную типа `int32_t` для записи. При `FRE_OK` в `*value`
хранится копия, которую можно использовать после возврата из обработчика.
Срок действия дескриптора ограничен текущим вызовом.

Для Number допустимы только целые значения в диапазоне
`-2147483648 … 2147483647` включительно. Отрицательный ноль превращается в 0,
значения Boolean false и true — в 0 и 1 соответственно. Дробное число,
NaN, любая бесконечность, выход за пределы диапазона,
null ActionScript или любая строка String дают `FRE_TYPE_MISMATCH`.
Для больших положительных значений подходит [чтение без знака](FREGETOBJECTASUINT32.ru.md).

При ошибке результат не меняется. Если в этом потоке нет активного вызова,
возвращается `FRE_WRONG_THREAD`. Нулевой указатель на результат даёт
`FRE_INVALID_ARGUMENT`. Устаревший или чужой ненулевой дескриптор даёт
`FRE_INVALID_OBJECT`.

Пока в этом потоке [захвачен ByteArray](FREACQUIREBYTEARRAY.ru.md),
функция возвращает `FRE_ILLEGAL_STATE`.

## Пример

В обработчике проверим, задаёт ли первый аргумент отрицательное смещение.
Для -12 [результат Boolean](FRENEWOBJECTFROMBOOL.ru.md) равен true, для -0
он равен false. Если аргумент отсутствует, передано дробное значение вроде
1.5 или создать результат не удалось, ActionScript получит null.

```c
int32_t offset;
FREObject result;
if (argc == 0 || FREGetObjectAsInt32(argv[0], &offset) != FRE_OK)
{
    return NULL;
}
if (FRENewObjectFromBool(offset < 0, &result) != FRE_OK)
{
    return NULL;
}
return result;
```

[Проверка типа](FREGETOBJECTTYPE.ru.md) · [Объявление](../include/flashvm/fre_values.h) · [Реализация](../src/capi/fre_integers.cpp) · [Справка AIR](https://docs.ruffle.rs/en_US/air/extensions/WSb464b1207c184b14-3cc0068d12938aa99c0-8000.html)
