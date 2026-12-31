# API FRE · Числа, строки и null

[English](fre-c-api-values.md) · [Курс](fre-c-start.ru.md) · [API](fre-c-api-context.ru.md)

![Три байта данных A, ноль, B и четвёртый байт терминатора FRE](images/fre-c-api-values.svg)

Компонуйте с `flashvm`. Вызывайте функции из активного обработчика в его потоке. `FREObject` действует временно. Его нельзя разыменовывать, освобождать, пересылать или сохранять для следующих вызовов. Верните действующий дескриптор или NULL. Сохранить значение можно в [слоте ActionScript](fre-c-api-context.ru.md).

## Сигнатуры

```c
#include "flashvm/fre_values.h"

FREResult FREGetObjectType(FREObject object, FREObjectType *objectType);
FREResult FREGetObjectAsDouble(FREObject object, double *value);
FREResult FRENewObjectFromDouble(double value, FREObject *object);
FREResult FREGetObjectAsBool(FREObject object, uint32_t *value);
FREResult FRENewObjectFromBool(uint32_t value, FREObject *object);
FREResult FREGetObjectAsInt32(FREObject object, int32_t *value);
FREResult FRENewObjectFromInt32(int32_t value, FREObject *object);
FREResult FREGetObjectAsUint32(FREObject object, uint32_t *value);
FREResult FRENewObjectFromUint32(uint32_t value, FREObject *object);
FREResult FREGetObjectAsUTF8(FREObject object, uint32_t *length, const uint8_t **value);
FREResult FRENewObjectFromUTF8(uint32_t length, const uint8_t *value, FREObject *object);
```

## Допустимые значения

**[Тип](../../flashVM/doc/FREGETOBJECTTYPE.ru.md)** для NULL равен `FRE_TYPE_NULL`. Остальные поддержанные типы — `FRE_TYPE_NUMBER`, `FRE_TYPE_BOOLEAN`, `FRE_TYPE_STRING`, `FRE_TYPE_BYTEARRAY` и `FRE_TYPE_BITMAPDATA`, `FRE_TYPE_ARRAY`, `FRE_TYPE_VECTOR` и `FRE_TYPE_OBJECT`. Если хост передаёт неподдерживаемый объект или undefined, он получит `FVM_UNSUPPORTED` до входа в обработчик. Возврат NULL из обработчика передаёт null ActionScript.

**ByteArray.** [Получите](../../flashVM/doc/FREACQUIREBYTEARRAY.ru.md) временную копию для записи и [освободите](../../flashVM/doc/FRERELEASEBYTEARRAY.ru.md) по тому же дескриптору для фиксации. Во время правки доступно только освобождение. Ячейка контекста принимает примитивы. [Перестановка цветов](fre-c-bytes.ru.md).

**BitmapData.** [Захват](../../flashVM/doc/FREACQUIREBITMAPDATA2.ru.md), [отметка](../../flashVM/doc/FREINVALIDATEBITMAPDATARECT.ru.md) и [освобождение](../../flashVM/doc/FRERELEASEBITMAPDATA.ru.md). [Урок](fre-c-bitmap.ru.md).

**Array / Vector.** [Length](../../flashVM/doc/FREGETARRAYLENGTH.ru.md), [Read](../../flashVM/doc/FREGETARRAYELEMENTAT.ru.md), [Resize](../../flashVM/doc/FRESETARRAYLENGTH.ru.md), [Write](../../flashVM/doc/FRESETARRAYELEMENTAT.ru.md). [Урок / Tutorial](fre-c-array.ru.md).

**Object.** [FREGetObjectProperty](../../flashVM/doc/FREGETOBJECTPROPERTY.ru.md) · [FRESetObjectProperty](../../flashVM/doc/FRESETOBJECTPROPERTY.ru.md)

**Number.** [AsDouble](../../flashVM/doc/FREGETOBJECTASDOUBLE.ru.md) требует Number. [FromDouble](../../flashVM/doc/FRENEWOBJECTFROMDOUBLE.ru.md) создаёт Number. [AsInt32](../../flashVM/doc/FREGETOBJECTASINT32.ru.md) принимает целые от −2147483648 до 2147483647. [AsUint32](../../flashVM/doc/FREGETOBJECTASUINT32.ru.md) принимает от 0 до 4294967295. Обе целочисленные функции чтения принимают Boolean как 0 или 1 и отклоняют дроби, NaN и бесконечность. [FromInt32](../../flashVM/doc/FRENEWOBJECTFROMINT32.ru.md) и [FromUint32](../../flashVM/doc/FRENEWOBJECTFROMUINT32.ru.md) создают Number.

**Boolean.** [AsBool](../../flashVM/doc/FREGETOBJECTASBOOL.ru.md) требует Boolean и записывает 0 или 1. [FromBool](../../flashVM/doc/FRENEWOBJECTFROMBOOL.ru.md) превращает любое ненулевое значение в true. Число 1 при чтении как Boolean даст ошибку типа.

**String.** [AsUTF8](../../flashVM/doc/FREGETOBJECTASUTF8.ru.md) возвращает заимствованные неизменяемые байты. Скопируйте их до следующей операции FRE или выхода из обработчика. [FromUTF8](../../flashVM/doc/FRENEWOBJECTFROMUTF8.ru.md) копирует вход. Обе длины указаны в байтах **включая завершающий ноль**. Внутренние нули значимы. Вызовите следующую функцию из обработчика и сравните с [проверками строк](../../flashVM/tests/fre_script_data.cpp).

```c
#include "flashvm/fre_values.h"

FREObject label(void)
{
    static const uint8_t bytes[] = {'A', 0, 'B', 0};
    FREObject result;
    if (FRENewObjectFromUTF8(sizeof(bytes), bytes, &result) != FRE_OK)
    {
        return NULL;
    }
    return result;
}
```

При чтении результата через FRE длина равна 4. У соответствующего `FVM_Value` в хосте поле `string_size` равно 3. Вызов strlen дал бы всего 1. Пустая строка в FRE занимает один байт терминатора.

## Ошибки

Проверяйте `FRE_OK` до чтения результата. При отказе выходы сохраняются. Неверный примитив даёт `FRE_TYPE_MISMATCH`, устаревший дескриптор внутри вызова — `FRE_INVALID_OBJECT`, обращение вне обработчика — `FRE_WRONG_THREAD`, отсутствие места для выхода из-за нулевого указателя — `FRE_INVALID_ARGUMENT`. При нехватке памяти возможен `FRE_INSUFFICIENT_MEMORY`. [Лимит данных](../../flashVM/doc/FRE_ADAPTER.ru.md) на вызов равен 64 МиБ или меньшему ненулевому пределу памяти VM. Аргументы, новые дескрипторы и копии строк расходуют его.

[Назад](fre-c-api-context.ru.md) · [Дальше](fre-c-api-status.ru.md)
