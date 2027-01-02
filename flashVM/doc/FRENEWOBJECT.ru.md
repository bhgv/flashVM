# FRENewObject

**0.3136.** В вызове AIR можно создать экземпляр публичного наследника Object, уже инициализированного в вызывающем фильме.

У встроенных имён сохраняется приоритет. Для публичного класса AS3 укажите короткое имя без пакета либо полное имя с точкой или двойным двоеточием. [Поиск](../src/avm2/reflection_definitions.inc) учитывает каждый просмотренный класс в бюджете скрипта. Доступны видимые определения собственного домена вызывающего фильма после завершения инициализации скрипта. Отложенные скрипты не запускаются, родительские фильмы не просматриваются. Для интерфейсов, экранных классов и неизвестных имён возвращается FRE_NO_SUCH_NAME.

В [исполняемой проверке](../tests/fre_air_record.inc) расширение вызывает `FRENewObject((const uint8_t *)"GuestRecord", 1, &arg, &result, &thrown)`. Аргумент 5 создаёт отдельный объект с полем code, равным 5. При передаче 0 этот конструктор бросает число 0. При FRE_ACTIONSCRIPT_ERROR результат сохраняется, а брошенное значение передаётся по запросу. Побочные эффекты конструктора сохраняются. Срок жизни токенов и ограничения совпадают с [FRECallObjectMethod](FRECALLOBJECTMETHOD.ru.md).

**0.3130 · Error.** Укажите Error, TypeError либо другой [встроенный класс ошибок AVM2](../src/avm2/error.cpp). Для классов пакета flash.errors нужен префикс, например flash.errors.IOError или flash.errors::IOError. Можно не передавать аргументы, передать сообщение String или сообщение и точный знаковый int32 типа Number. По умолчанию используются пустая строка и ноль. [Конструктор](../src/capi/fre_error_construct.inc) сохраняет внутренние нули, не запускает неявные преобразования и скриптовые конструкторы. [Проверки бюджета и времени жизни](../tests/fre_error_construct.inc).

**0.3128.** [FRECallObjectMethod](FRECALLOBJECTMETHOD.ru.md#vector) работает с диапазонами и числовыми буферами.

## Vector

Внутри обработчика этот фрагмент создаёт буфер из трёх координат (3, 0, 0) с фиксированной длиной. Вызов transformVectors у [Matrix3D](FRECALLOBJECTMETHOD.ru.md#matrix3d) принимает его и как источник, и как назначение. Можно менять значения по индексам даже при fixed=true.

```c
FREObject args[2], xyz;
FREResult result = FRENewObjectFromDouble(3, &args[0]);
if (result == FRE_OK) {
    result = FRENewObjectFromBool(1, &args[1]);
}
if (result == FRE_OK) {
    result = FRENewObject((const uint8_t *)"Vector.<Number>", 2, args, &xyz, 0);
}
if (result == FRE_OK) {
    result = FRESetArrayElementAt(xyz, 0, args[0]);
}
```

Укажите имя в форме `Vector.<T>`. Поддерживаются int, uint, Number, *, Object, String, Vector3D и BitmapData. Кроме BitmapData, каждый из этих типов можно вложить ещё на один уровень, например `Vector.<Vector.<Number>>`. Принимаются также имена рефлексии AVM2, например `__AS3__.vec::Vector.<flash.geom::Vector3D>`, и полные исходные имена вроде `Vector.<flash.display.BitmapData>`. Неизвестный класс даёт FRE_NO_SUCH_NAME без вызова кода гостя.

Первый аргумент — целый Number от 0 до 4294967295, второй — Boolean. По умолчанию длина равна нулю, fixed выключен. Проверяются размер плотных данных в байтах, бюджет обработчика и лимит работы VM. При ошибке выходной токен не меняется. Результат имеет тип FRE_TYPE_VECTOR. Свойства length и fixed доступны через FREGetObjectProperty и FRESetObjectProperty. Дробная длина даёт FRE_INVALID_ARGUMENT. При фиксированной длине попытка её задать даёт FRE_READ_ONLY. Для смены размера сначала запишите false в fixed.

[Реализация](../src/capi/fre_vector_construct.inc) · [Примеры и проверка бюджета](../tests/fre_method_vectors.inc)

## Другие конструкторы

**0.3121 · Date.** Пример создания даты начала эпохи внутри вызова FRE

```c
FREObject epoch, ms;
FREResult result = FRENewObjectFromDouble(0, &ms);
if (result == FRE_OK) {
    result = FRENewObject((const uint8_t *)"Date", 1, &ms, &epoch, 0);
}
```

**0.3114 · ByteArray.** [FRECallObjectMethod](FRECALLOBJECTMETHOD.ru.md) поддерживает readObject() и writeObject(value) на полном локальном ByteArray с objectEncoding 3. При сериализации гостевые обработчики не запускаются. При отказе позиция и данные сохраняются.

[English](FRENEWOBJECT.md) · [Адаптер FRE](FRE_ADAPTER.ru.md) · [Доступ к Array](FREGETARRAYELEMENTAT.ru.md)

Создаёт новый встроенный Object, Array, Point, Rectangle, Matrix, ColorTransform, Vector3D, Matrix3D, Vector, Date, ByteArray или BitmapData в действующем обработчике владельца исходного адаптера FRE FlashVM.

```c
#include "flashvm/fre_values.h"

FREResult FRENewObject(const uint8_t *className, uint32_t argc,
                      FREObject argv[], FREObject *object,
                      FREObject *thrownException);
```

Линковать с `flashvm`. Имя класса — регистрозависимый корректный UTF-8 с завершающим нулём, не более 1024 байтов без нуля. Поддержаны точные имена:

- `Object`: ноль аргументов либо один AS null; новый обычный Object с исходным встроенным прототипом. В создавшем объект вызове [FRESetObjectProperty](FRESETOBJECTPROPERTY.ru.md) позволяет добавлять собственные поля.
- `Array`: без аргументов — пустой. Один Number задаёт точную целую разреженную длину (0..4294967295) без выделения пропусков. Остальные списки аргументов копируют допустимые текущие локальные токены в собственные элементы, включая AS null. Строки копируются в VM с точной длиной, включая внутренний ноль. Ссылки на объекты сохраняют идентичность.

- `flash.geom.Point` и `flash.geom.Rectangle` принимают до двух и четырёх конечных Number соответственно. Поля x, y, width и height следуют в этом порядке, пропущенные значения равны нулю. Допустимы короткие имена и разделитель `::`. Объекты имеют встроенные прототипы и тип FRE_TYPE_OBJECT. Разрешены прямые [чтение](FREGETOBJECTPROPERTY.ru.md) и [запись](FRESETOBJECTPROPERTY.ru.md) числовых полей, а также краёв, углов и размера Rectangle. Point.length доступна только для чтения. На поля, токен и корень отводится четыре либо шесть записей [FVM_Value](../include/flashvm/value.h#L26). [Проверка лимитов и сборки мусора](../tests/fre_geometry.inc).

- [`flash.geom.Matrix`](../src/capi/fre_matrix.hpp), `flash.geom::Matrix` и `Matrix` принимают до шести конечных Number в порядке a, b, c, d, tx, ty. Пропущенные коэффициенты берутся из единичной матрицы (1, 0, 0, 1, 0, 0). Это локальный тип AVM2 с закрытыми слотами и FRE_TYPE_OBJECT. Коэффициенты, токен и корень занимают восемь ячеек [FVM_Value](../include/flashvm/value.h#L26). [Методы](FRECALLOBJECTMETHOD.ru.md) · [Проверки](../tests/fre_matrix.inc).

- [`flash.geom.ColorTransform`](../src/capi/fre_color_construct.inc) также доступен как `flash.geom::ColorTransform` и `ColorTransform`. До восьми конечных Number задают сначала множители RGBA, затем смещения RGBA. По умолчанию множители равны 1, смещения равны 0. Закрытое состояние доступно через [BitmapData.colorTransform](FRECALLOBJECTMETHOD.ru.md). Для отдельных каналов и упакованного `color` используйте [FREGetObjectProperty](FREGETOBJECTPROPERTY.ru.md) и [FRESetObjectProperty](FRESETOBJECTPROPERTY.ru.md).

- [Vector](#vector) принимает необязательную длину и флаг fixed. Тип элемента задаётся в имени класса.

- [Matrix3D](FRECALLOBJECTMETHOD.ru.md#matrix3d) принимает необязательный Vector.&lt;Number&gt; из 16 коэффициентов по столбцам. Без аргумента, при null или другой длине получается единичная матрица. Допустимы также flash.geom.Matrix3D и flash.geom::Matrix3D.

- [Vector3D](FRECALLOBJECTMETHOD.ru.md#vector3d) принимает от нуля до четырёх конечных Number в порядке x, y, z, w. Пропущенные координаты равны нулю. Допустимы также имена flash.geom.Vector3D и flash.geom::Vector3D.

- [Date](../src/capi/fre_date.inc) принимает от нуля до семи аргументов типа Number. Без аргументов берётся текущее время. Один аргумент задаёт миллисекунды от начала 1970 года UTC. От двух до семи аргументов задают год, месяц с нуля, число с единицы, часы, минуты, секунды и миллисекунды местного времени. По умолчанию число равно 1, время суток равно нулю. Строки дают FRE_TYPE_MISMATCH. См. [FRECallObjectMethod](FRECALLOBJECTMETHOD.ru.md#date).

- `flash.utils.ByteArray` (также `flash.utils::ByteArray` и `ByteArray`): без аргументов создаёт пустой локальный буфер в big-endian с position=0 и defaultObjectEncoding текущего домена AVM2 (AMF3 при прямом вызове хоста). Затем [задать длину](FRESETOBJECTPROPERTY.ru.md) и заполнить через [FREAcquireByteArray](FREACQUIREBYTEARRAY.ru.md).

- `flash.display.BitmapData` (также `flash.display::BitmapData` и `BitmapData`): два обязательных точных целых Number width/height (1–2880), необязательная точная Boolean transparent (true по умолчанию), необязательный точный Number uint ARGB (0xffffffff по умолчанию). Используется зарегистрированный нативный тип и прямое свойство prototype, без геттера, watcher или скриптового конструктора; отсутствующий или изменённый дескриптор отклоняется. Непрозрачный режим принудительно задаёт альфу 255. В бюджет кадра списываются 4×width×height байт плюс корни токена; [захват BitmapData](FREACQUIREBITMAPDATA2.ru.md) имеет отдельный временный бюджет.

Передать `argv` при ненулевом `argc` и ненулевой доступный для записи `object`. При успехе новый токен удерживает объект до возврата. Вернуть его вызывающему или использовать с другими операциями FRE; между вызовами токен не сохранять. Поиск классов гостя, вызов свойств, скриптового конструктора и преобразование типов не выполняются; подмена глобальной переменной гостя не подменяет конструктор. Необязательный `thrownException` никогда не записывается, поскольку это подмножество не выполняет гостевой код. Ошибка сохраняет `object`.

| Статус | Значение |
| --- | --- |
| FRE_WRONG_THREAD | Нет активного обработчика в потоке |
| FRE_ILLEGAL_STATE | Нет живого владельца, захвачен bitmap/ByteArray, нет встроенного прототипа, исчерпаны токены или бюджет работы |
| FRE_INVALID_ARGUMENT | Нет указателя, недопустимое имя, аргументы Object/ByteArray, размеры/цвет BitmapData или длина Array |
| FRE_TYPE_MISMATCH | Не точный Number/Boolean для BitmapData |
| FRE_INVALID_OBJECT | Неизвестный, устаревший или чужой токен |
| FRE_NO_SUCH_NAME | Корректное имя за пределами поддерживаемых классов |
| FRE_INSUFFICIENT_MEMORY | Отказ выделения либо превышение бюджета |

Прежний бюджет обработчика 64 МиБ (или меньший настроенный лимит памяти) учитывает два sizeof([FVM_Value](../include/flashvm/value.h#L26)) для токена/корня, один sizeof([FVM_Value](../include/flashvm/value.h#L26)) на заполненную ячейку и байты копируемых строк с нулём. Разреженные пропуски не являются ячейками. Проверка и заполнение Array расходуют существующий бюджет исполнения. Нет внешнего ввода, блокирующего I/O или общего конструктора классов AIR.

### Пример

Создать Array из Number и null. Если один из вызовов не удался, вернуть AS null, а не недействительный токен.

```c
FREObject items[2], result;
if (FRENewObjectFromInt32(42, &items[0]) != FRE_OK) {
    return NULL;
}
items[1] = NULL;
if (FRENewObject((const uint8_t *)"Array", 2, items, &result, NULL) != FRE_OK) {
    return NULL;
}
return result;
```

[Объявление](../include/flashvm/fre_values.h) · [Реализация](../src/capi/fre_construct.cpp) · [Тесты AIR SWF51/GC/бюджета из исходников](../tests/fre_construct.cpp). Произвольные конструкторы классов, полная передача исключений, добавление динамических свойств и чужой SDK ABI — отдельные открытые задачи.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Value` | struct | [include/flashvm/value.h:26](../include/flashvm/value.h#L26) |
<!-- source-links:end -->
