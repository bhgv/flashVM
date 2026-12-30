# FREReleaseByteArray

[English](FRERELEASEBYTEARRAY.md) · [Адаптер FRE](FRE_ADAPTER.ru.md#byte-array) · [C API](API_INDEX.ru.md) · [Захват](FREACQUIREBYTEARRAY.ru.md)

Записать изменения ByteArray в AVM2 и завершить эксклюзивный доступ.

```c
#include "flashvm/fre_values.h"

FREResult FREReleaseByteArray(FREObject object);
```

Линковка с `flashvm`. После каждого успешного [захвата](FREACQUIREBYTEARRAY.ru.md)
вызовите эту функцию один раз в том же потоке, даже для пустого массива или
при чтении без записи. Передайте исходный токен. У двух аргументов,
ссылающихся на один ByteArray, токены различаются.

При `FRE_OK` FlashVM записывает ровно исходное число байтов, освобождает
временную копию и возвращает её размер в бюджет. Изменение полей дескриптора
не влияет на адрес и размер записи. Сохраняются сам объект, его длина,
позиция, endian и objectEncoding. Указатель теряет силу сразу, токен доступен
до возврата из обработчика. Последующее исключение не отменит успешную запись.

| Отказ | Причина |
| --- | --- |
| `FRE_WRONG_THREAD` | В этом потоке нет активного вызова. |
| `FRE_INVALID_OBJECT` | Устаревший или чужой ненулевой токен. |
| `FRE_TYPE_MISMATCH` | Примитив, в том числе null. |
| `FRE_ILLEGAL_STATE` | Нет захвата, передан другой токен ByteArray, изменился размер или массив перестал быть локальным и полностью доступным. |

При отказе записи нет. Если захват был активен, он сохраняется и можно
повторить вызов с правильным токеном. При возврате без освобождения вызов
завершается ошибкой [`FVM_ERROR`](../include/flashvm/flashvm.h#L45). При любом выходе из обработчика, включая
исключение, FlashVM отбрасывает изменения незакрытого захвата. После
выхода указатель недействителен.

## Пример

В [зарегистрированном обработчике](FVM_FRE_CONTEXT_CREATE.ru.md) вернём
последний байт как [Number](FRENEWOBJECTFROMUINT32.ru.md). Сохраним байт в локальной переменной и создадим
результат **после** освобождения. Для пустого массива после освобождения
вернём null.

```c
FREByteArray view;
FREObject result;
uint32_t last = 0;
if (!argc || FREAcquireByteArray(argv[0], &view) != FRE_OK)
{
    return NULL;
}
if (view.length)
{
    last = view.bytes[view.length - 1];
}
if (FREReleaseByteArray(argv[0]) != FRE_OK || !view.length)
{
    return NULL;
}
return FRENewObjectFromUint32(last, &result) == FRE_OK ? result : NULL;
```

[Объявление](../include/flashvm/fre_values.h#L149) · [FREByteArray](../include/flashvm/fre_values.h#L127) · [FREResult](../include/flashvm/fre_values.h#L22) · [Реализация](../src/capi/fre_byte_array.cpp) · [Тест AIR](../tests/fre_byte_array.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
<!-- source-links:end -->
