# FREGetObjectAsUint32

[English](FREGETOBJECTASUINT32.md) · [Адаптер FRE](FRE_ADAPTER.ru.md) · [Создание Number из uint32_t](FRENEWOBJECTFROMUINT32.ru.md)

Прочитать неотрицательное количество или индекс из аргумента обработчика
в переменную C типа `uint32_t`. FlashVM хранит целые числа как
`FRE_TYPE_NUMBER` и проверяет значение перед преобразованием.

```c
#include "flashvm/fre_values.h"

FREResult FREGetObjectAsUint32(FREObject object, uint32_t *value);
```

Линковка с `flashvm`. Вызывайте синхронно в потоке обработчика. В `object`
передайте действующий заимствованный дескриптор, в `value` — ненулевой
указатель на переменную типа `uint32_t` для записи. При `FRE_OK` в `*value`
хранится копия, которую можно использовать после возврата из обработчика.
Срок действия дескриптора ограничен текущим вызовом.

Для Number допустимы только целые значения в диапазоне
`0 … 4294967295` включительно. Отрицательный ноль превращается в 0,
значения Boolean false и true — в 0 и 1 соответственно. Дробное число,
NaN, любая бесконечность, отрицательное число, выход за пределы диапазона,
null ActionScript или любая строка String дают `FRE_TYPE_MISMATCH`.
Для отрицательных смещений подходит [чтение со знаком](FREGETOBJECTASINT32.ru.md).

При ошибке результат не меняется. Если в этом потоке нет активного вызова,
возвращается `FRE_WRONG_THREAD`. Нулевой указатель на результат даёт
`FRE_INVALID_ARGUMENT`. Устаревший или чужой ненулевой дескриптор даёт
`FRE_INVALID_OBJECT`.

Пока в этом потоке [захвачен ByteArray](FREACQUIREBYTEARRAY.ru.md),
функция возвращает `FRE_ILLEGAL_STATE`.

## Пример

В обработчике переведём целое число секунд из первого аргумента в полные
минуты. Для 125 [результат](FRENEWOBJECTFROMUINT32.ru.md) равен 2. При 125.5
или -1 ошибка возникнет до деления. Если нет аргумента или вызов FRE
завершился ошибкой, ActionScript получит null.

```c
uint32_t seconds;
FREObject minutes;
if (argc == 0 || FREGetObjectAsUint32(argv[0], &seconds) != FRE_OK)
{
    return NULL;
}
if (FRENewObjectFromUint32(seconds / 60U, &minutes) != FRE_OK)
{
    return NULL;
}
return minutes;
```

[Проверка типа](FREGETOBJECTTYPE.ru.md) · [Объявление](../include/flashvm/fre_values.h) · [Реализация](../src/capi/fre_integers.cpp) · [Справка AIR](https://docs.ruffle.rs/en_US/air/extensions/WSb464b1207c184b147369a19812938b30242-8000.html)
