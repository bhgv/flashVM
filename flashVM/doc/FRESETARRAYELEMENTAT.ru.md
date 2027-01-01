# FRESetArrayElementAt

**0.3127.** [FRENewObject](FRENEWOBJECT.ru.md#vector) создаёт типизированные векторы. Чтение и запись length и fixed доступны через свойства. При fixed=true длина защищена, существующие элементы можно менять.

**0.3126.** [Matrix3D](FRECALLOBJECTMETHOD.ru.md#matrix3d). Метод decompose() выдаёт Vector.&lt;Vector3D&gt;. Элементы принимают Vector3D текущего владельца и null.

[English](FRESETARRAYELEMENTAT.md) · [FRE](FRE_ADAPTER.ru.md#collections) · [API](API_INDEX.ru.md) · [Tutorial / Урок](../../ide/tutorials/fre-c-array.ru.md)

```c
#include "flashvm/fre_values.h"
FREResult FRESetArrayElementAt(FREObject arrayOrVector, uint32_t index, FREObject value);
```

Записать текущий токен обработчика (включая NULL для AS null) в index —
uint32_t от нуля. Последний индекс Array — 0xfffffffe; 0xffffffff не индекс.
Присваивание за длиной Array разреженно увеличивает длину до index + 1.
Новая ячейка расходует sizeof([FVM_Value](../include/flashvm/value.h#L26)) из бюджета обработчика. Строки
копируются в VM с точной длиной, включая конечный ноль. Атрибут readonly
ячейки и неизменяемая длина при увеличении дают FRE_READ_ONLY.
Альтернативные индексные дескрипторы или наблюдатель длины отклоняются с
FRE_ILLEGAL_STATE.

Для Vector можно заменить ячейку либо дописать ровно на позиции length,
если он не фиксированный. Больший индекс даёт FRE_INVALID_ARGUMENT,
добавление в фиксированный — FRE_READ_ONLY. Числовые специализации требуют
Number (int и uint — целое в своём диапазоне 32 бит). String допускает
String или null; Object и wildcard — любое поддерживаемое FRE-значение.
Вложенный Vector должен иметь точную специализацию, BitmapData — локальный
растр; остальные ссылочные типы допускают null, произвольные объекты AS
пока не поддерживаются. Несовпадение типа даёт FRE_TYPE_MISMATCH. Скриптовое
приведение и повторный вход через геттеры не выполняются. При росте действуют
лимиты FRESetArrayLength.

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
FREObject count;
if (argc != 1 || FRENewObjectFromInt32(42, &count) != FRE_OK ||
    FRESetArrayElementAt(argv[0], 0, count) != FRE_OK)
{
    return NULL;
}
return argv[0];
```

[FREGetArrayLength](FREGETARRAYLENGTH.ru.md) · [FREGetArrayElementAt](FREGETARRAYELEMENTAT.ru.md) · [FRESetArrayLength](FRESETARRAYLENGTH.ru.md)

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
