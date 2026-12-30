# FREAcquireBitmapData2

[English](FREACQUIREBITMAPDATA2.md) · [API](API_INDEX.ru.md) · [FRE](FRE_ADAPTER.ru.md) · [Tutorial / Урок](../../ide/tutorials/fre-c-bitmap.ru.md)

```c
#include "flashvm/fre_values.h"

FREResult FREAcquireBitmapData2(FREObject object, FREBitmapData2 *out);
```

Захватить отдельную изменяемую копию живого локального AVM2 BitmapData
в потоке обработчика. Передайте действующий токен объекта и адрес записи
для заполнения. Линковка с `flashvm`. При успехе width и height — размеры
в пикселях, `hasAlpha` равно 1 для прозрачного и 0 для непрозрачного растра.
Слова содержат прямой ARGB32 (число `0xAARRGGBB`) в порядке байтов хоста,
а не последовательность байтов RGBA. `lineStride32` — число 32-битных слов
в строке, не байтов; во FlashVM равно width. Строки идут сверху вниз,
`isPremultiplied` равно 0. Для непрозрачного растра альфа принудительно равна
255 при захвате и записи.

Указатель `bits32` принадлежит адаптеру и действителен только до успешного
освобождения или конца обработчика. Изменение полей записи не меняет размеры.
Для каждой изменённой области вызовите
[FREInvalidateBitmapDataRect](FREINVALIDATEBITMAPDATARECT.ru.md), затем
[FREReleaseBitmapData](FRERELEASEBITMAPDATA.ru.md) с исходным токеном.
Неотмеченные слова не записываются. Разрешено только одно активное
представление ByteArray или BitmapData; в этом потоке остальные FRE-операции
блокируются, кроме соответствующей отметки и освобождения. Не сохраняйте,
не освобождайте сами и не передавайте указатель в другой поток.
Для переносимости используйте [FREAcquireBitmapData2](FREACQUIREBITMAPDATA2.ru.md)
с явным направлением строк.

| Результат | Причина |
| --- | --- |
| `FRE_OK` | Запись заполнена; освобождение обязательно даже при чтении. |
| `FRE_WRONG_THREAD` | Нет обработчика в этом потоке. |
| `FRE_ILLEGAL_STATE` | Уже есть захват; растр уничтожен или хранилище некорректно. |
| `FRE_INVALID_ARGUMENT` | Нулевой адрес выходной записи. |
| `FRE_INVALID_OBJECT` | Устаревший или чужой ненулевой токен. |
| `FRE_TYPE_MISMATCH` | Не локальный BitmapData (в том числе null). |
| `FRE_INSUFFICIENT_MEMORY` | Ошибка выделения или превышен остаток бюджета. |

При отказе выходные поля сохраняются. Для N = width × height временный
расход равен 4N + ceil(N/8) байт. Предельные размеры соответствуют текущему
лимиту BitmapData VM 2880 × 2880; общий бюджет вызова — 64 МиБ либо меньший
ненулевой настроенный лимит памяти, с учётом токенов аргументов и строк.
См. [адаптер](FRE_ADAPTER.ru.md#bitmap) и [лимиты](../../docs/LIMITS.ru.md).

Расширенная запись добавляет `isInvertedY` перед указателем. FlashVM задаёт 0; в иных реализациях учитывайте указанное направление.

## Пример

Тело зарегистрированного обработчика. При успехе верхний левый пиксель становится оранжевым, остальные не меняются.

```c
FREBitmapData2 view;
if (!argc || FREAcquireBitmapData2(argv[0], &view) != FRE_OK)
{
    return NULL;
}
view.bits32[0] = 0xffe89030U;
if (FREInvalidateBitmapDataRect(argv[0], 0, 0, 1, 1) != FRE_OK)
{
    FREReleaseBitmapData(argv[0]);
    return NULL;
}
return FREReleaseBitmapData(argv[0]) == FRE_OK ? argv[0] : NULL;
```

[Header / Объявление](../include/flashvm/fre_values.h) · [Implementation / Реализация](../src/capi/fre_bitmap_data.cpp) · [Tests / Проверки](../tests/fre_bitmap_data.cpp)
