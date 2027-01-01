# FRESetArrayLength

**0.3127.** [FRENewObject](FRENEWOBJECT.ru.md#vector) создаёт типизированные векторы. Чтение и запись length и fixed доступны через свойства. При fixed=true длина защищена, существующие элементы можно менять.

[English](FRESETARRAYLENGTH.md) · [FRE](FRE_ADAPTER.ru.md#collections) · [API](API_INDEX.ru.md) · [Tutorial / Урок](../../ide/tutorials/fre-c-array.ru.md)

```c
#include "flashvm/fre_values.h"
FREResult FRESetArrayLength(FREObject arrayOrVector, uint32_t length);
```

Установить length в элементах (uint32_t). Увеличение Array разреженное:
пропуски не заполняются, память на каждую ячейку не выделяется. Уменьшение
удаляет собственные индексы от length после проверки затронутых ячеек и
дескрипторов. Неизменяемая длина или неудаляемый затронутый индекс дают
FRE_READ_ONLY без усечения. Альтернативные индексные геттеры, именованные
данные, наблюдатели или специальные атрибуты в диапазоне могут дать
FRE_ILLEGAL_STATE. Обычные неиндексные свойства сохраняются.

Vector плотный. При уменьшении хвост удаляется, при увеличении числовые
элементы заполняются нулём, ссылочные — null; фиксированный Vector даёт
FRE_READ_ONLY даже при попытке установить прежнюю длину. Действуют прежние
лимиты Vector по памяти и работе и остаток бюджета FRE. Расход —
sizeof([FVM_Value](../include/flashvm/value.h#L26)), умноженный на новую длину при выделении ёмкости либо на
модуль изменения длины без выделения. При превышении памяти —
FRE_INSUFFICIENT_MEMORY, при исчерпании работы/отмене — FRE_ILLEGAL_STATE.

Линковка с flashvm; вызов только в своём активном обработчике. FRE_WRONG_THREAD
вне вызова, FRE_ILLEGAL_STATE при активном захвате ByteArray/BitmapData или
нештатном состоянии, FRE_INVALID_OBJECT для чужого/устаревшего ненулевого
токена, FRE_TYPE_MISMATCH для значения не Array/Vector, FRE_INSUFFICIENT_MEMORY
при отказе памяти. Нулевой адрес обязательного выхода — FRE_INVALID_ARGUMENT.
Успех FRE_OK. Это адаптер исходного C-интерфейса для собственных локальных
коллекций: классы-наследники Array, наследуемые индексные геттеры и произвольные
объекты пока не реализованы. Не сохранять токены между вызовами.

## Пример

Тело зарегистрированного C89 обработчика, возвращает null при отказе.

```c
if (argc != 1 || FRESetArrayLength(argv[0], 2) != FRE_OK)
{
    return NULL;
}
return argv[0];
```

[FREGetArrayLength](FREGETARRAYLENGTH.ru.md) · [FREGetArrayElementAt](FREGETARRAYELEMENTAT.ru.md) · [FRESetArrayElementAt](FRESETARRAYELEMENTAT.ru.md)

[Declaration / Объявление](../include/flashvm/fre_values.h) · [Implementation / Реализация](../src/capi/fre_collection_calls.cpp) · [Storage / Хранилище](../src/capi/fre_collections.cpp) · [Tests / Проверки](../tests/fre_collections.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Value` | struct | [include/flashvm/value.h:26](../include/flashvm/value.h#L26) |
<!-- source-links:end -->
