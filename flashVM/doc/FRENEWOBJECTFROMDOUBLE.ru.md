# FRENewObjectFromDouble

[English](FRENEWOBJECTFROMDOUBLE.md) · [Адаптер FRE](FRE_ADAPTER.ru.md) · [Чтение Number](FREGETOBJECTASDOUBLE.ru.md)

Создать временное число ActionScript типа Number из значения C типа `double`,
чтобы доверенный нативный обработчик мог вернуть результат вычисления во FlashVM.

```c
#include "flashvm/fre_values.h"

FREResult FRENewObjectFromDouble(double value, FREObject *object);
```

Линковка с `flashvm`. Вызывайте синхронно в потоке обработчика. Передайте число
по значению и ненулевой указатель `object` на переменную для записи. При
`FRE_OK` в неё записывается дескриптор, которым владеет адаптер. Верните его
или передайте другой функции FRE в том же вызове. Не освобождайте дескриптор
и не сохраняйте его для следующих вызовов.

При ошибке выход не меняется. Если в потоке нет активного вызова,
возвращается `FRE_WRONG_THREAD`. Нулевой указатель на результат даёт
`FRE_INVALID_ARGUMENT`. При ошибке выделения памяти или превышении
[бюджета вызова](FRE_ADAPTER.ru.md) возвращается `FRE_INSUFFICIENT_MEMORY`.
При выдаче дескриптора возможно краткое ожидание блокировки реестра.
Если закончились номера дескрипторов, функция возвращает `FRE_ILLEGAL_STATE`.

Пока в этом потоке [захвачен ByteArray](FREACQUIREBYTEARRAY.ru.md),
функция возвращает `FRE_ILLEGAL_STATE`.

## Пример

[Обработчик-счётчик](FVM_FRE_CONTEXT_CREATE.ru.md) возвращает число полученных аргументов. Для трёх аргументов
ActionScript получит 3, при ошибке создания результата — null.

```c
FREObject count;
if (FRENewObjectFromDouble((double)argc, &count) != FRE_OK)
{
    return NULL;
}
return count;
```

[Проверка типа](FREGETOBJECTTYPE.ru.md) · [Объявление](../include/flashvm/fre_values.h#L75) · [Реализация](../src/capi/fre_values.cpp)
