# FREGetObjectType

**0.3135 · [FRE](FRECALLOBJECTMETHOD.ru.md).** Публичные методы, слоты и аксессоры локальных наследников Object доступны с общим бюджетом AIR.

**0.3126.** [Matrix3D](FRECALLOBJECTMETHOD.ru.md#matrix3d) имеет тип FRE_TYPE_OBJECT. Свойство position возвращает независимый Vector3D, rawData — копию Vector.&lt;Number&gt; из 16 чисел по столбцам. Для записи присвойте изменённую копию обратно. Для rawData значение null и длина, отличная от 16, не меняют матрицу. determinant доступен только для чтения.

**0.3122.** [Vector3D](FRECALLOBJECTMETHOD.ru.md#vector3d) имеет тип FRE_TYPE_OBJECT. Расширение может изменять x, y, z и w конечными Number. Свойства length и lengthSquared доступны только для чтения.

**0.3121 · Date.** Для встроенной даты из [FRENewObject](FRENEWOBJECT.ru.md) или readObject() возвращается FRE_TYPE_OBJECT.

[ColorTransform](FRENEWOBJECT.ru.md) возвращает FRE_TYPE_OBJECT. Закрытое состояние проверяется без вызова геттеров.

[Point и Rectangle](FRENEWOBJECT.ru.md) имеют тип FRE_TYPE_OBJECT. Доступны собственные конечные координаты x и y, а у Rectangle также width и height. Геттеры, сеттеры и наблюдатели не вызываются.

[English](FREGETOBJECTTYPE.md) · [Адаптер FRE](FRE_ADAPTER.ru.md)

Определить тип аргумента, чтобы выбрать функцию чтения. Адаптер FlashVM
для исходного кода расширений различает Number, Boolean, String, Object, ByteArray, BitmapData, Array, Vector и null.

```c
#include "flashvm/fre_values.h"

FREResult FREGetObjectType(FREObject object, FREObjectType *objectType);
```

Линковка с `flashvm`. Вызывайте синхронно из доверенного нативного обработчика
в его потоке. Адаптер владеет дескриптором `object` в течение этого вызова.
Нулевой дескриптор обозначает null в ActionScript. В `objectType` передайте
ненулевой указатель на переменную для записи.

При `FRE_OK` результат равен `FRE_TYPE_NUMBER`, `FRE_TYPE_BOOLEAN`,
`FRE_TYPE_STRING`, `FRE_TYPE_BYTEARRAY`, `FRE_TYPE_BITMAPDATA`, `FRE_TYPE_ARRAY`, `FRE_TYPE_VECTOR`, `FRE_TYPE_OBJECT` или `FRE_TYPE_NULL`. При ошибке выход не меняется.
Если в текущем потоке нет активного вызова, функция возвращает
`FRE_WRONG_THREAD`. Нулевой указатель на результат даёт `FRE_INVALID_ARGUMENT`,
ненулевой дескриптор вне текущего вызова — `FRE_INVALID_OBJECT`.

Пока в этом потоке [захвачен ByteArray](FREACQUIREBYTEARRAY.ru.md) или [BitmapData](FREACQUIREBITMAPDATA.ru.md),
функция возвращает `FRE_ILLEGAL_STATE`.

## Пример

Замените тело обработчика из [примера регистрации](FVM_FRE_CONTEXT_CREATE.ru.md)
кодом ниже. Он вернёт первый аргумент без изменений, если это строка.
При отсутствии аргумента, ошибке проверки или другом типе он возвращает null.
Проверка типа избавляет от копирования строки.

```c
FREObjectType kind;
if (argc > 0 && FREGetObjectType(argv[0], &kind) == FRE_OK &&
    kind == FRE_TYPE_STRING)
{
    return argv[0];
}
return NULL;
```

Чтение [Number](FREGETOBJECTASDOUBLE.ru.md), [Boolean](FREGETOBJECTASBOOL.ru.md)
и [String](FREGETOBJECTASUTF8.ru.md).

[Объявление](../include/flashvm/fre_values.h#L65) · [Коды типов](../include/flashvm/fre_values.h#L40) · [Реализация](../src/capi/fre_values.cpp)
