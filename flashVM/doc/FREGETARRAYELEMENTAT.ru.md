# FREGetArrayElementAt

**0.3127.** [FRENewObject](FRENEWOBJECT.ru.md#vector) создаёт типизированные векторы. Чтение и запись length и fixed доступны через свойства. При fixed=true длина защищена, существующие элементы можно менять.

**0.3126.** [Matrix3D](FRECALLOBJECTMETHOD.ru.md#matrix3d). Метод decompose() выдаёт Vector.&lt;Vector3D&gt;. Элементы принимают Vector3D текущего владельца и null.

[English](FREGETARRAYELEMENTAT.md) · [FRE](FRE_ADAPTER.ru.md#collections) · [API](API_INDEX.ru.md) · [Tutorial / Урок](../../ide/tutorials/fre-c-array.ru.md)

```c
#include "flashvm/fre_values.h"
FREResult FREGetArrayElementAt(FREObject arrayOrVector, uint32_t index, FREObject *value);
```

Прочитать index (uint32_t от нуля) из собственного индексного хранилища
обычного локального Array или плотного буфера Vector. При успехе записать
свежий временный токен в ненулевой выход value. Пропуски, индексы за длиной
Array и элементы undefined дают **ненулевой** недействительный токен с FRE_OK:
FREGetObjectType для него возвращает FRE_INVALID_OBJECT. Настоящий AS null
даёт нулевой токен с типом FRE_TYPE_NULL. Индекс Vector на границе длины
или за ней даёт FRE_INVALID_ARGUMENT.

Извлечённый поддерживаемый объект удерживается корнем до конца обработчика,
даже если его удалить из коллекции. Дополнительный расход корня —
sizeof([FVM_Value](../include/flashvm/value.h#L26)) на токен. Повторные чтения выдают свежие токены, строки
учитываются вместе с нулём. Неподдерживаемые типы и неверные строки отклоняются.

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
FREObject value;
if (argc != 1 || FREGetArrayElementAt(argv[0], 0, &value) != FRE_OK)
{
    return NULL;
}
{
    FREObjectType type;
    return FREGetObjectType(value, &type) == FRE_OK ? value : NULL;
}
```

[FREGetArrayLength](FREGETARRAYLENGTH.ru.md) · [FRESetArrayLength](FRESETARRAYLENGTH.ru.md) · [FRESetArrayElementAt](FRESETARRAYELEMENTAT.ru.md)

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
