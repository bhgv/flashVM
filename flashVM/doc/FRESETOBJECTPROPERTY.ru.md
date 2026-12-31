# FRESetObjectProperty

[English](FRESETOBJECTPROPERTY.md) · [Адаптер FRE](FRE_ADAPTER.ru.md#properties) · [API](API_INDEX.ru.md)

Заменить существующее собственное открытое свойство без исполнения ActionScript.

```c
#include "flashvm/fre_values.h"
FREResult FRESetObjectProperty(FREObject object, const uint8_t *propertyName,
    FREObject value, FREObject *thrownException);
```

Линковка с flashvm. `object` — локальный токен обычного Object.
`propertyName` — [то же ограниченное имя UTF-8](FREGETOBJECTPROPERTY.ru.md).
`value` — действующий локальный токен (NULL записывает null ActionScript),
без преобразования. `thrownException` может быть NULL и не меняется,
поскольку скрипт не исполняется.

FRE_OK заменяет существующее значение через барьер GC. Строки копируются
в VM до публикации; байты с нулём учитываются в остатке бюджета вызова.
Токены нельзя сохранять между обработчиками. Новые свойства не создаются,
поиска по прототипу, вызовов getter/setter, приведения и watcher нет.
FRE_READ_ONLY для свойства только чтения. Коды FRE_NO_SUCH_NAME,
FRE_TYPE_MISMATCH, FRE_INVALID_OBJECT, FRE_INVALID_ARGUMENT, FRE_WRONG_THREAD,
FRE_ILLEGAL_STATE и FRE_INSUFFICIENT_MEMORY соответствуют контракту чтения;
при отказе бюджета работы — FRE_ILLEGAL_STATE. Свойство и выход исключения
при отказе неизменны. Только активный обработчик владельца.

## Пример

В зарегистрированном обработчике с argc и argv:

```c
FREObject score;
if (argc == 1 && FRENewObjectFromInt32(42, &score) == FRE_OK &&
    FRESetObjectProperty(argv[0], (const uint8_t *)"score", score, NULL) == FRE_OK)
{
    return argv[0];
}
return NULL;
```

[FREGetObjectProperty](FREGETOBJECTPROPERTY.ru.md) · [Тесты](../tests/fre_properties.cpp) · [Реализация](../src/capi/fre_properties.cpp) · [Объявление](../include/flashvm/fre_values.h#L248)
