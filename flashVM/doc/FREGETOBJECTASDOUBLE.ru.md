# FREGetObjectAsDouble

[English](FREGETOBJECTASDOUBLE.md) · [Адаптер FRE](FRE_ADAPTER.ru.md) · [Создание Number](FRENEWOBJECTFROMDOUBLE.ru.md)

Прочитать число ActionScript типа Number в переменную C типа `double`. Так
доверенный нативный обработчик получает аргумент FlashVM для вычислений.

```c
#include "flashvm/fre_values.h"

FREResult FREGetObjectAsDouble(FREObject object, double *value);
```

Линковка с `flashvm`. Вызывайте синхронно в потоке, где выполняется обработчик.
Передайте действующий заимствованный дескриптор `object` и ненулевой указатель
`value` на переменную для записи. При `FRE_OK` вызывающий получает копию числа
и может сохранить её после возврата из обработчика. Срок действия дескриптора
ограничен вызовом.

При ошибке выход не меняется. Если в этом потоке нет активного вызова,
возвращается `FRE_WRONG_THREAD`. Нулевой указатель на результат даёт
`FRE_INVALID_ARGUMENT`, ненулевой дескриптор вне текущего вызова —
`FRE_INVALID_OBJECT`. Для null, Boolean и String возвращается
`FRE_TYPE_MISMATCH`. Неявного преобразования в число нет.

Пока в этом потоке [захвачен ByteArray](FREACQUIREBYTEARRAY.ru.md),
функция возвращает `FRE_ILLEGAL_STATE`.

## Пример

Обработчик удваивает первый аргумент. Если аргумент отсутствует, имеет другой
тип или создать результат не удалось, ActionScript получает null.

```c
double input;
FREObject result;
if (argc == 0 || FREGetObjectAsDouble(argv[0], &input) != FRE_OK)
{
    return NULL;
}
if (FRENewObjectFromDouble(2.0 * input, &result) != FRE_OK)
{
    return NULL;
}
return result;
```

[Проверка типа](FREGETOBJECTTYPE.ru.md) · [Объявление](../include/flashvm/fre_values.h#L70) · [Реализация](../src/capi/fre_values.cpp)
