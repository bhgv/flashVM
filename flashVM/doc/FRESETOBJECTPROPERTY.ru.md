# FRESetObjectProperty

**0.3135 · [FRE](FRECALLOBJECTMETHOD.ru.md).** Публичные методы, слоты и аксессоры локальных наследников Object доступны с общим бюджетом AIR.

**0.3127.** [FRENewObject](FRENEWOBJECT.ru.md#vector) создаёт типизированные векторы. Чтение и запись length и fixed доступны через свойства. При fixed=true длина защищена, существующие элементы можно менять.

**0.3126.** [Matrix3D](FRECALLOBJECTMETHOD.ru.md#matrix3d) имеет тип FRE_TYPE_OBJECT. Свойство position возвращает независимый Vector3D, rawData — копию Vector.&lt;Number&gt; из 16 чисел по столбцам. Для записи присвойте изменённую копию обратно. Для rawData значение null и длина, отличная от 16, не меняют матрицу. determinant доступен только для чтения.

**0.3122.** [Vector3D](FRECALLOBJECTMETHOD.ru.md#vector3d) имеет тип FRE_TYPE_OBJECT. Расширение может изменять x, y, z и w конечными Number. Свойства length и lengthSquared доступны только для чтения.

**0.3121 · Date.** Запись числовых полей встроенной даты. Список полей и ограничения см. в [FRECallObjectMethod](FRECALLOBJECTMETHOD.ru.md#date).

**0.3115 · Обычный Object.** FRESetObjectProperty создаёт собственные поля в Object, созданном FRENewObject в текущем вызове. У входных объектов сохраняется возможность заменить уже имеющееся записываемое поле.

[Matrix](FRENEWOBJECT.ru.md) предоставляет шесть конечных чисел a, b, c, d, tx, ty. Обращайтесь по этим именам, индексы закрытых слотов недоступны. Подменённые дескрипторы отклоняются. Запись соблюдает флаги чтения. [Проверки](../tests/fre_matrix.inc).

[ColorTransform](FRENEWOBJECT.ru.md) открывает четыре множителя `redMultiplier`, `greenMultiplier`, `blueMultiplier`, `alphaMultiplier` и четыре смещения `redOffset`, `greenOffset`, `blueOffset`, `alphaOffset`. Поле AS3 `color` возвращает упакованный RGB. При записи младшие 24 бита задают смещения RGB, множители RGB обнуляются, оба параметра альфы сохраняются. Передавайте токены конечных чисел Number. Адаптер сверяет обе встроенные функции доступа, отклоняет затенённые имена и скрывает внутреннее имя `rgb`. См. [композицию и пример для растра](FRECALLOBJECTMETHOD.ru.md) и [тесты](../tests/fre_bitmap_color.inc).

[Point и Rectangle](FRENEWOBJECT.ru.md) имеют тип FRE_TYPE_OBJECT. Собственные координаты x и y, а у Rectangle ещё width и height. Point.length доступна только для чтения. У Rectangle доступны left, top, right, bottom, topLeft, bottomRight и size. При чтении угла или размера получается независимый Point. Для изменения обеих осей присвойте свойству Point. Сдвиг левого или верхнего края сохраняет противоположный край. При задании right или bottom размер может стать отрицательным. Ошибка одного компонента отменяет всё изменение. Адаптер проверяет нативный дескриптор, обходится без вызовов гостя и принимает только конечные координаты. [Тесты геометрии](../tests/fre_geometry.inc) · [Методы](FRECALLOBJECTMETHOD.ru.md).

[Доступ FRE к пикселям BitmapData](FRECALLOBJECTMETHOD.ru.md). Для FRE_TYPE_BITMAPDATA доступны width и height в пикселях, логическое transparent и rect. Чтение rect выдаёт новый [Rectangle](../tests/fre_bitmap_bounds.inc) с началом (0,0) и размерами всего растра. Внутреннее имя rectangle недоступно. Запись возвращает FRE_READ_ONLY. Освобождённый растр и захваченное представление дают FRE_ILLEGAL_STATE.

[English](FRESETOBJECTPROPERTY.md) · [Адаптер FRE](FRE_ADAPTER.ru.md#properties) · [API](API_INDEX.ru.md)

Заменить существующее собственное открытое свойство без исполнения ActionScript.

```c
#include "flashvm/fre_values.h"
FREResult FRESetObjectProperty(FREObject object, const uint8_t *propertyName,
    FREObject value, FREObject *thrownException);
```

Линковка с flashvm. `object` — локальный токен обычного Object, Date или ByteArray.
`propertyName` — [то же ограниченное имя UTF-8](FREGETOBJECTPROPERTY.ru.md).
`value` — действующий локальный токен (NULL записывает null ActionScript),
без преобразования. `thrownException` может быть NULL и не меняется,
поскольку скрипт не исполняется.

FRE_OK заменяет существующее значение через барьер GC. Строки копируются
в VM до публикации; байты с нулём учитываются в остатке бюджета вызова.
Токены нельзя сохранять между обработчиками. Нет присваиваний по прототипу,
вызовов getter/setter, приведения и watcher.
FRE_READ_ONLY для свойства только чтения. Коды FRE_NO_SUCH_NAME,
FRE_TYPE_MISMATCH, FRE_INVALID_OBJECT, FRE_INVALID_ARGUMENT, FRE_WRONG_THREAD,
FRE_ILLEGAL_STATE и FRE_INSUFFICIENT_MEMORY соответствуют контракту чтения;
при отказе бюджета работы — FRE_ILLEGAL_STATE. Свойство и выход исключения
при отказе неизменны. Только активный обработчик владельца.

С v0.2987 полный локальный ByteArray допускает запись length и position (точный Number uint), objectEncoding (0 или 3), endian (точная строка bigEndian или littleEndian). bytesAvailable только для чтения. Неподходящий тип или дробное/отрицательное число — FRE_TYPE_MISMATCH; иное число objectEncoding — FRE_INVALID_ARGUMENT. При изменении длины используется общий ограниченный resize VM, нулевое заполнение, сохранение префикса, ограничение position новой длиной. Рост списывается из логического бюджета кадра без возврата при уменьшении; захват байтов требует отдельного временного бюджета. Изменение размера domainMemory, общей Worker-памяти или префикса URLStream не допускается. Отказ оставляет данные неизменными. См. [реализацию](../src/capi/fre_byte_properties.cpp) и [тест](../tests/fre_construct.cpp).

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

### Создание результата

Новые поля можно добавлять только обычному Object, созданному функцией FRENewObject в текущем кадре. Это работает и через второй токен того же объекта. Сборщик сохраняет запись до возврата. В следующем вызове можно заменить уже имеющееся записываемое поле. Добавление ключа у входного объекта или записи, считанной из AMF3, даёт FRE_NO_SUCH_NAME. Для числовых ключей используется индексное хранилище. Новое именное поле стоит sizeof([FVM_Value](../include/flashvm/value.h#L26)) плюс байты имени с нулём. Числовая ячейка стоит sizeof([FVM_Value](../include/flashvm/value.h#L26)). При замене стоимость ячейки повторно не списывается. Значение строки учитывается отдельно. Отклоняются ключ __proto__, новое поле constructor и совпадения со свойствами встроенного прототипа. Гостевой код не запускается.

[Срок действия](../tests/fre_property_creation.inc) · [Запись и чтение AMF3](../tests/fre_method_amf.inc) · [Кадр](../src/capi/fre_frame.hpp)

Пример создаёт запись с числовым полем. При успехе верните выходной токен из текущего обработчика.

~~~c
static FREResult make_record(FREObject *output)
{
    FREObject result, score;
    FREResult status;
    if (!output)
        return FRE_INVALID_ARGUMENT;
    status = FRENewObject((const uint8_t *)"Object", 0, 0, &result, 0);
    if (status == FRE_OK)
        status = FRENewObjectFromInt32(42, &score);
    if (status == FRE_OK)
        status = FRESetObjectProperty(result, (const uint8_t *)"score", score, 0);
    if (status == FRE_OK)
        *output = result;
    return status;
}
~~~

[FREGetObjectProperty](FREGETOBJECTPROPERTY.ru.md) · [Тесты](../tests/fre_properties.cpp) · [Реализация](../src/capi/fre_properties.cpp) · [Объявление](../include/flashvm/fre_values.h#L248)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Value` | struct | [include/flashvm/value.h:26](../include/flashvm/value.h#L26) |
<!-- source-links:end -->
