# FRENewObjectFromInt32

[English](FRENEWOBJECTFROMINT32.md) · [Адаптер FRE](FRE_ADAPTER.ru.md) · [Чтение int32_t](FREGETOBJECTASINT32.ru.md)

Вернуть во FlashVM 32-битное целое число со знаком из C как временное
значение ActionScript типа Number. Адаптер точно представляет каждое
значение `int32_t`. Функция [FREGetObjectType](FREGETOBJECTTYPE.ru.md)
возвращает `FRE_TYPE_NUMBER`. Во FlashVM у целых чисел нет отдельного
признака типа.

```c
#include "flashvm/fre_values.h"

FREResult FRENewObjectFromInt32(int32_t value, FREObject *object);
```

Линковка с `flashvm`. Вызывайте синхронно в потоке обработчика. В `value`
передайте число из диапазона `-2147483648 … 2147483647` включительно. В `object`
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

Вернём отрицательное смещение из функции расширения. ActionScript получит
Number со значением -12. Если передать это число в другой обработчик, его
можно прочитать через [FREGetObjectAsInt32](FREGETOBJECTASINT32.ru.md).
При ошибке выделения памяти пример вернёт null.

```c
int32_t offset = -12;
FREObject result;
if (FRENewObjectFromInt32(offset, &result) != FRE_OK)
{
    return NULL;
}
return result;
```

[Объявление](../include/flashvm/fre_values.h) · [Реализация](../src/capi/fre_integers.cpp) · [Справка AIR](https://docs.ruffle.rs/en_US/air/extensions/WSb464b1207c184b141d31980e12938cef3a0-8000.html)
