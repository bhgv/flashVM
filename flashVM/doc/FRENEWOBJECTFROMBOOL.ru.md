# FRENewObjectFromBool

[English](FRENEWOBJECTFROMBOOL.md) · [Адаптер FRE](FRE_ADAPTER.ru.md) · [Чтение Boolean](FREGETOBJECTASBOOL.ru.md)

Вернуть результат условия C в виде Boolean для ActionScript из доверенного
нативного обработчика.

```c
#include "flashvm/fre_values.h"

FREResult FRENewObjectFromBool(uint32_t value, FREObject *object);
```

Линковка с `flashvm`. В беззнаковом 32-битном `value` ноль означает false,
любое ненулевое значение — true. В `object` передайте ненулевой указатель на
переменную для записи дескриптора. При `FRE_OK` верните дескриптор или
используйте его в другой функции FRE в том же вызове. Адаптер владеет им до
возврата из обработчика. Не освобождайте его и не передавайте в другой поток.

Вызов синхронный. При ошибке выход не меняется. Если в текущем потоке нет
активного вызова, возвращается `FRE_WRONG_THREAD`. Нулевой указатель на
результат даёт `FRE_INVALID_ARGUMENT`. При исчерпании
[бюджета вызова](FRE_ADAPTER.ru.md) или ошибке выделения памяти возвращается
`FRE_INSUFFICIENT_MEMORY`, при исчерпании номеров дескрипторов —
`FRE_ILLEGAL_STATE`. При выдаче дескриптора возможно краткое ожидание
блокировки реестра.

Пока в этом потоке [захвачен ByteArray](FREACQUIREBYTEARRAY.ru.md),
функция возвращает `FRE_ILLEGAL_STATE`.

## Пример

Обработчик возвращает true, если получен хотя бы один аргумент. Явно переданный
null тоже считается аргументом. При ошибке создания результата возвращается null.

```c
FREObject present;
if (FRENewObjectFromBool(argc, &present) != FRE_OK)
{
    return NULL;
}
return present;
```

[Проверка типа](FREGETOBJECTTYPE.ru.md) · [Объявление](../include/flashvm/fre_values.h#L85) · [Реализация](../src/capi/fre_values.cpp)
