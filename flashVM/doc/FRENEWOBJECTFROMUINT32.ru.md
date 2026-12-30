# FRENewObjectFromUint32

[English](FRENEWOBJECTFROMUINT32.md) · [Адаптер FRE](FRE_ADAPTER.ru.md) · [Чтение uint32_t](FREGETOBJECTASUINT32.ru.md)

Вернуть во FlashVM 32-битное целое число без знака из C как временное
значение ActionScript типа Number. Адаптер точно представляет каждое
значение `uint32_t`. Функция [FREGetObjectType](FREGETOBJECTTYPE.ru.md)
возвращает `FRE_TYPE_NUMBER`. Во FlashVM у целых чисел нет отдельного
признака типа.

```c
#include "flashvm/fre_values.h"

FREResult FRENewObjectFromUint32(uint32_t value, FREObject *object);
```

Линковка с `flashvm`. Вызывайте синхронно в потоке обработчика. В `value`
передайте число из диапазона `0 … 4294967295` включительно. В `object`
передайте ненулевой указатель на записываемую переменную типа `FREObject`.
При `FRE_OK` в `*object` записывается дескриптор, которым владеет адаптер.
Верните его или используйте в другой функции FRE в этом же обработчике.
Не освобождайте дескриптор и не храните его для следующих вызовов.

При ошибке результат не меняется. Если в этом потоке нет активного вызова,
возвращается `FRE_WRONG_THREAD`. Нулевой указатель на результат даёт
`FRE_INVALID_ARGUMENT`. При ошибке выделения памяти или превышении
[бюджета вызова](FRE_ADAPTER.ru.md) возвращается `FRE_INSUFFICIENT_MEMORY`.
При выдаче дескриптора возможно краткое ожидание блокировки реестра.
Если закончились номера дескрипторов, функция возвращает `FRE_ILLEGAL_STATE`.

Пока в этом потоке [захвачен ByteArray](FREACQUIREBYTEARRAY.ru.md),
функция возвращает `FRE_ILLEGAL_STATE`.

## Пример

Вернём максимальное 32-битное значение без знака. ActionScript получит
Number со значением 4294967295. [Чтение без знака](FREGETOBJECTASUINT32.ru.md)
пройдёт успешно, а [чтение со знаком](FREGETOBJECTASINT32.ru.md) даст
`FRE_TYPE_MISMATCH`. При ошибке выделения памяти пример вернёт null.

```c
uint32_t maximum = 4294967295UL;
FREObject result;
if (FRENewObjectFromUint32(maximum, &result) != FRE_OK)
{
    return NULL;
}
return result;
```

[Объявление](../include/flashvm/fre_values.h) · [Реализация](../src/capi/fre_integers.cpp) · [Справка AIR](https://docs.ruffle.rs/en_US/air/extensions/WSb464b1207c184b147214de1c12938d33cce-8000.html)
