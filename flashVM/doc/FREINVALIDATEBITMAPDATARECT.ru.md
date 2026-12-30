# FREInvalidateBitmapDataRect

[English](FREINVALIDATEBITMAPDATARECT.md) · [API](API_INDEX.ru.md) · [FRE](FRE_ADAPTER.ru.md) · [Tutorial / Урок](../../ide/tutorials/fre-c-bitmap.ru.md)

```c
#include "flashvm/fre_values.h"

FREResult FREInvalidateBitmapDataRect(FREObject object, uint32_t x, uint32_t y,
    uint32_t width, uint32_t height);
```

Отметить прямоугольник захваченного растра для последующей записи.
Начало координат — левый верхний пиксель. Все четыре беззнаковых аргумента
измеряются в пикселях; width и height — размеры, а не конечные координаты.
Полуоткрытая область должна помещаться в исходные захваченные размеры:
x ≤ W, y ≤ H, width ≤ W − x, height ≤ H − y.
Пустые области внутри этого диапазона успешны и ничего не отмечают.

Несколько вызовов образуют точное объединение областей, а не один охватывающий
прямоугольник. До [освобождения](FRERELEASEBITMAPDATA.ru.md) нет записи и
перерисовки. Отмеченные пиксели копируются из буфера в момент release; отмечать
можно до или после изменения. Освобождение без отметки отбрасывает все правки.

Результат `FRE_OK` при успехе; `FRE_INVALID_ARGUMENT` при выходе за границы,
`FRE_WRONG_THREAD` вне обработчика, `FRE_INVALID_OBJECT` для устаревшего или
чужого ненулевого токена, `FRE_TYPE_MISMATCH` для другого типа,
`FRE_ILLEGAL_STATE` при отсутствии активного захвата именно этим токеном.
При отказе прежняя маска сохраняется. Линковка с `flashvm`.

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
