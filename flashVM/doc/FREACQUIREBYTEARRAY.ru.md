# FREAcquireByteArray

[English](FREACQUIREBYTEARRAY.md) · [Адаптер FRE](FRE_ADAPTER.ru.md#byte-array) · [C API](API_INDEX.ru.md) · [Освобождение](FRERELEASEBYTEARRAY.ru.md)

Прочитать или изменить локальный ByteArray AVM2, переданный в функцию расширения.

```c
#include "flashvm/fre_values.h"

FREResult FREAcquireByteArray(FREObject object, FREByteArray *out);
```

Линковка с `flashvm`. Вызывайте синхронно в потоке обработчика. Передайте
токен текущего аргумента и доступный для записи дескриптор. При `FRE_OK`
поле `out->length` содержит полную длину в байтах независимо от позиции.
Указатель `out->bytes` ведёт к изменяемой копии с нулевого смещения.
Терминатора нет. У пустого массива длина равна нулю, указатель равен NULL.
Даже пустой массив нужно [освободить](FRERELEASEBYTEARRAY.ru.md) с тем же
токеном до возврата из обработчика.

До освобождения адаптер владеет копией и вычитает её длину из
[остатка бюджета вызова](FRE_ADAPTER.ru.md#byte-array). Не передавайте указатель
в другой поток и не сохраняйте его. Не меняйте размер и не освобождайте
память вручную. До освобождения из API FRE доступна только функция
`FREReleaseByteArray`. Проверьте [тип](FREGETOBJECTTYPE.ru.md) и прочитайте
остальные аргументы заранее.

| Отказ | Причина |
| --- | --- |
| `FRE_WRONG_THREAD` | В этом потоке нет активного вызова. |
| `FRE_ILLEGAL_STATE` | Уже есть захват ByteArray или BitmapData, память общая для Worker или буфер служит внутренним хранилищем потока данных. |
| `FRE_INVALID_ARGUMENT` | Нулевой указатель на результат. |
| `FRE_INVALID_OBJECT` | Устаревший или чужой ненулевой токен. |
| `FRE_TYPE_MISMATCH` | Примитив, в том числе null. |
| `FRE_INSUFFICIENT_MEMORY` | Копия превышает остаток бюджета или память выделить не удалось. |

При отказе оба поля сохраняют свои значения, новый захват не создаётся.

На время вызова VM удерживает объект аргумента от сборки мусора.
Не запускайте сборку из обработчика.

## Пример

Замените тело [зарегистрированного обработчика](FVM_FRE_CONTEXT_CREATE.ru.md)
этим кодом на C89. Для последовательности `01 00 FF` он заменит первый байт
на `2A` и вернёт тот же ByteArray. Пустой массив останется пустым.

```c
FREByteArray view;
if (!argc || FREAcquireByteArray(argv[0], &view) != FRE_OK)
{
    return NULL;
}
if (view.length)
{
    view.bytes[0] = 0x2a;
}
return FREReleaseByteArray(argv[0]) == FRE_OK ? argv[0] : NULL;
```

[Объявление](../include/flashvm/fre_values.h#L140) · [FREByteArray](../include/flashvm/fre_values.h#L127) · [FREResult](../include/flashvm/fre_values.h#L22) · [Реализация](../src/capi/fre_byte_array.cpp) · [Тест AIR](../tests/fre_byte_array.cpp)
