# FREGetObjectProperty

**0.3135 · [FRE](FRECALLOBJECTMETHOD.ru.md).** Публичные методы, слоты и аксессоры локальных наследников Object доступны с общим бюджетом AIR.

**0.3130 · Error.** Токен исключения из [FRECallObjectMethod](FRECALLOBJECTMETHOD.ru.md) и Error, созданный через [FRENewObject](FRENEWOBJECT.ru.md), имеют тип FRE_TYPE_OBJECT. Читайте name и message как строки, errorID как Number. Все три поля доступны через FRE только для чтения. [Обработчик](../src/capi/fre_error.inc) проверяет метку локальной ошибки и отклоняет аксессоры, наблюдатели и дополнительные поля. [Тест AIR](../tests/fre_air_guest.inc) читает TypeError 1009 после обращения к полю null, возвращает исключение как данные и проверяет его после сборки.

**0.3127.** [FRENewObject](FRENEWOBJECT.ru.md#vector) создаёт типизированные векторы. Чтение и запись length и fixed доступны через свойства. При fixed=true длина защищена, существующие элементы можно менять.

**0.3126.** [Matrix3D](FRECALLOBJECTMETHOD.ru.md#matrix3d) имеет тип FRE_TYPE_OBJECT. Свойство position возвращает независимый Vector3D, rawData — копию Vector.&lt;Number&gt; из 16 чисел по столбцам. Для записи присвойте изменённую копию обратно. Для rawData значение null и длина, отличная от 16, не меняют матрицу. determinant доступен только для чтения.

**0.3122.** [Vector3D](FRECALLOBJECTMETHOD.ru.md#vector3d) имеет тип FRE_TYPE_OBJECT. Расширение может изменять x, y, z и w конечными Number. Свойства length и lengthSquared доступны только для чтения.

**0.3121 · Date.** Чтение числовых полей встроенной даты. Список полей и ограничения см. в [FRECallObjectMethod](FRECALLOBJECTMETHOD.ru.md#date).

**0.3115 · Обычный Object.** [FRESetObjectProperty](FRESETOBJECTPROPERTY.ru.md) создаёт собственные поля в Object, созданном FRENewObject в текущем вызове. У входных объектов сохраняется возможность заменить уже имеющееся записываемое поле.

[Matrix](FRENEWOBJECT.ru.md) предоставляет шесть конечных чисел a, b, c, d, tx, ty. Обращайтесь по этим именам, индексы закрытых слотов недоступны. Подменённые дескрипторы отклоняются. Запись соблюдает флаги чтения. [Проверки](../tests/fre_matrix.inc).

[ColorTransform](FRENEWOBJECT.ru.md) открывает четыре множителя `redMultiplier`, `greenMultiplier`, `blueMultiplier`, `alphaMultiplier` и четыре смещения `redOffset`, `greenOffset`, `blueOffset`, `alphaOffset`. Поле AS3 `color` возвращает упакованный RGB. При записи младшие 24 бита задают смещения RGB, множители RGB обнуляются, оба параметра альфы сохраняются. Передавайте токены конечных чисел Number. Адаптер сверяет обе встроенные функции доступа, отклоняет затенённые имена и скрывает внутреннее имя `rgb`. См. [композицию и пример для растра](FRECALLOBJECTMETHOD.ru.md) и [тесты](../tests/fre_bitmap_color.inc).

[Point и Rectangle](FRENEWOBJECT.ru.md) имеют тип FRE_TYPE_OBJECT. Собственные координаты x и y, а у Rectangle ещё width и height. Point.length доступна только для чтения. У Rectangle доступны left, top, right, bottom, topLeft, bottomRight и size. При чтении угла или размера получается независимый Point. Для изменения обеих осей присвойте свойству Point. Сдвиг левого или верхнего края сохраняет противоположный край. При задании right или bottom размер может стать отрицательным. Ошибка одного компонента отменяет всё изменение. Адаптер проверяет нативный дескриптор, обходится без вызовов гостя и принимает только конечные координаты. [Тесты геометрии](../tests/fre_geometry.inc) · [Методы](FRECALLOBJECTMETHOD.ru.md).

[Доступ FRE к пикселям BitmapData](FRECALLOBJECTMETHOD.ru.md). Для FRE_TYPE_BITMAPDATA доступны width и height в пикселях, логическое transparent и rect. Чтение rect выдаёт новый [Rectangle](../tests/fre_bitmap_bounds.inc) с началом (0,0) и размерами всего растра. Внутреннее имя rectangle недоступно. Запись возвращает FRE_READ_ONLY. Освобождённый растр и захваченное представление дают FRE_ILLEGAL_STATE.

[English](FREGETOBJECTPROPERTY.md) · [Адаптер FRE](FRE_ADAPTER.ru.md#properties) · [API](API_INDEX.ru.md)

Прочитать существующее собственное открытое свойство обычного Object владельца либо встроенное свойство Date, ByteArray или BitmapData.

```c
#include "flashvm/fre_values.h"
FREResult FREGetObjectProperty(FREObject object, const uint8_t *propertyName,
    FREObject *value, FREObject *thrownException);
```

Линковка с flashvm. `object` — действующий токен FRE_TYPE_OBJECT, FRE_TYPE_BYTEARRAY или FRE_TYPE_BITMAPDATA.
`propertyName` — UTF-8 с завершающим нулём, от 0 до 1024 байтов без нуля;
ведущие управляющие символы отклоняются. Числовые имена используют обычные
правила индексов. `value` — обязательный изменяемый выход токена.
`thrownException` необязателен и не изменяется: это подмножество без запуска скрипта.

FRE_OK выдаёт новый локальный токен; null — NULL, существующий undefined —
ненулевой недействительный токен. Извлечённые поддержанные объекты удерживаются
до возврата даже после изменения родителя. Каждый дополнительный корень
расходует sizeof([FVM_Value](../include/flashvm/value.h#L26)); копии строк — байты с нулём. Токен принадлежит
обработчику, недоступен другим потокам и не сохраняется после возврата.

FRE_NO_SUCH_NAME для отсутствующего, унаследованного имени и __proto__;
FRE_ILLEGAL_STATE при accessor, watcher, альтернативном индексном
представлении, неподдержанных атрибутах или активном захвате ByteArray/BitmapData.
FRE_INVALID_OBJECT для старого токена; FRE_TYPE_MISMATCH для неподдержанного
объекта или значения; FRE_INVALID_ARGUMENT для неверного имени или выхода;
FRE_WRONG_THREAD вне вызова; FRE_INSUFFICIENT_MEMORY при отказе выделения
или бюджете. Свойства readonly читаются. При отказе оба выхода неизменны.

С v0.2987 для полного локального ByteArray доступны встроенные поля length, position, bytesAvailable, objectEncoding и endian. Возвращаются снимки примитивов. Общие Worker-буферы и внутренние префиксы URLStream отклоняются с FRE_ILLEGAL_STATE; произвольные имена и индексы с FRE_NO_SUCH_NAME. Никакого вызова геттеров гостя. [Конструктор](FRENEWOBJECT.ru.md).

## Пример

В теле зарегистрированного обработчика с argc и argv:

```c
FREObject field;
if (argc == 1 && FREGetObjectProperty(argv[0],
        (const uint8_t *)"score", &field, NULL) == FRE_OK)
{
    FREObjectType type;
    if (FREGetObjectType(field, &type) == FRE_OK)
    {
        return field;
    }
}
return NULL;
```

[FRESetObjectProperty](FRESETOBJECTPROPERTY.ru.md) · [FREGetObjectType](FREGETOBJECTTYPE.ru.md) · [Тесты](../tests/fre_properties.cpp) · [Реализация](../src/capi/fre_properties.cpp) · [Объявление](../include/flashvm/fre_values.h#L237)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Value` | struct | [include/flashvm/value.h:26](../include/flashvm/value.h#L26) |
<!-- source-links:end -->
