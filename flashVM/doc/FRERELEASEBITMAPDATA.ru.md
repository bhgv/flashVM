# FREReleaseBitmapData

[English](FRERELEASEBITMAPDATA.md) · [API](API_INDEX.ru.md) · [FRE](FRE_ADAPTER.ru.md) · [Tutorial / Урок](../../ide/tutorials/fre-c-bitmap.ru.md)

```c
#include "flashvm/fre_values.h"

FREResult FREReleaseBitmapData(FREObject object);
```

Завершить [захват растра](FREACQUIREBITMAPDATA.ru.md) или
[расширенный захват](FREACQUIREBITMAPDATA2.ru.md) тем же токеном в том же
потоке обработчика. При успехе записать только пиксели, отмеченные через
[FREInvalidateBitmapDataRect](FREINVALIDATEBITMAPDATARECT.ru.md), затем освободить
копию и маску, вернуть их бюджет. Без отметок перерисовка не запрашивается.
В непрозрачном растре альфа остаётся 255. Заблокированный растр обновляется
по правилам lock/unlock VM.

Результат `FRE_OK` при успехе; `FRE_WRONG_THREAD` вне обработчика,
`FRE_INVALID_OBJECT` для устаревшего/чужого ненулевого токена,
`FRE_TYPE_MISMATCH` для другого типа, `FRE_ILLEGAL_STATE` при отсутствии
захвата этим токеном, уничтоженном или изменившемся хранилище либо
невозможности запланировать публикацию. При отказе буфер остаётся открытым,
пиксели не записываются. Выход из обработчика с незакрытым представлением,
в том числе при исключении, приводит к отказу вызова и отбрасыванию копии.
Освобождайте даже буфер, взятый только для чтения. Линковка с `flashvm`.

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
