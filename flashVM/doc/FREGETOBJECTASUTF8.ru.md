# FREGetObjectAsUTF8

[English](FREGETOBJECTASUTF8.md) · [Адаптер FRE](FRE_ADAPTER.ru.md) · [Создание String](FRENEWOBJECTFROMUTF8.ru.md)

Заимствовать байты UTF-8 строки ActionScript из доверенного нативного
обработчика. Возвращаемая длина **включает завершающий нулевой байт**.
Для пустой строки длина равна 1. Нули внутри строки входят в текст.

```c
#include "flashvm/fre_values.h"

FREResult FREGetObjectAsUTF8(FREObject object, uint32_t *length,
    const uint8_t **value);
```

Линковка с `flashvm`. Вызывайте синхронно в потоке обработчика с действующим
дескриптором `object`. Передайте два отдельных ненулевых указателя на
переменные для записи. При `FRE_OK` в `length` записывается число байтов,
в `value` — указатель на данные адаптера только для чтения. Если данные
понадобятся позже, скопируйте их до следующего вызова FRE или возврата
из обработчика. Не освобождайте полученный указатель.

При ошибке оба выхода сохраняются. Если в этом потоке нет активного вызова,
возвращается `FRE_WRONG_THREAD`. Отсутствие любого из выходов даёт
`FRE_INVALID_ARGUMENT`, ненулевой дескриптор вне текущего вызова —
`FRE_INVALID_OBJECT`. Для null и других значений, не имеющих типа String,
возвращается `FRE_TYPE_MISMATCH`.

Пока в этом потоке [захвачен ByteArray](FREACQUIREBYTEARRAY.ru.md),
функция возвращает `FRE_ILLEGAL_STATE`.

## Пример

Вернём размер текста в байтах UTF-8 как [Number](FRENEWOBJECTFROMDOUBLE.ru.md).
Для `A`, нулевого байта и `B` результат равен 3. Вызов `strlen` потерял бы
часть строки. При ошибке обработчик возвращает null.

```c
const uint8_t *bytes;
uint32_t length;
FREObject result;
if (argc == 0 || FREGetObjectAsUTF8(argv[0], &length, &bytes) != FRE_OK)
{
    return NULL;
}
if (FRENewObjectFromDouble((double)(length - 1), &result) != FRE_OK)
{
    return NULL;
}
return result;
```

[Проверка типа](FREGETOBJECTTYPE.ru.md) · [Объявление](../include/flashvm/fre_values.h#L93) · [Реализация](../src/capi/fre_values.cpp)
