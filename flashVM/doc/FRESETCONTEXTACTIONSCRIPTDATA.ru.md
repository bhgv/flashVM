# FRESetContextActionScriptData

[English](FRESETCONTEXTACTIONSCRIPTDATA.md) · [Адаптер FRE](FRE_ADAPTER.ru.md) · [Чтение значения](FREGETCONTEXTACTIONSCRIPTDATA.ru.md)

Сохранить примитивное значение ActionScript для следующих вызовов в том же
контексте расширения. У каждого контекста своё значение, независимое от
[нативного указателя](FRESETCONTEXTNATIVEDATA.ru.md).

```c
#include "flashvm/fre.h"

FREResult FRESetContextActionScriptData(FREContext context, FREObject value);
```

Линковка с `flashvm`. Вызывайте синхронно из инициализатора контекста, функции
расширения или финализатора контекста. Используйте именно тот `context`,
который передан активному обработчику в данном потоке. При
[явном освобождении контекста](FVM_FRE_CONTEXT_DISPOSE.ru.md) финализатор
сохраняет доступ даже после уничтожения VM.

В `value` FlashVM принимает дескриптор Number, Boolean или String из текущего
вызова. Передайте NULL, чтобы восстановить начальное значение null ActionScript.
При `FRE_OK` контекст владеет отдельной копией до замены, сброса или освобождения
контекста. Исходный дескриптор теряет силу при возврате из обработчика.
В строках сохраняются все внутренние нулевые байты. Из
[бюджета вызова](FRE_ADAPTER.ru.md) дополнительно расходуются только байты
копии String, включая завершающий ноль.

При ошибке прежнее значение сохраняется. Если в этом потоке нет активного
контекста, возвращается `FRE_WRONG_THREAD`. Внутри обработчика нулевой или
чужой контекст даёт `FRE_INVALID_ARGUMENT`. Устаревший или чужой ненулевой
дескриптор значения даёт `FRE_INVALID_OBJECT`. При отказе выделения памяти
или нехватке остатка бюджета возвращается `FRE_INSUFFICIENT_MEMORY`.

Пока в этом потоке [захвачен ByteArray](FREACQUIREBYTEARRAY.ru.md),
функция возвращает `FRE_ILLEGAL_STATE`. Попытка сохранить сам ByteArray
после освобождения даёт `FRE_TYPE_MISMATCH`.

## Пример

В функции расширения [создадим String](FRENEWOBJECTFROMUTF8.ru.md) из всех
четырёх байтов литерала, включая завершающий ноль. Сохраним строку и вернём
временный дескриптор текущему вызывающему. При любой ошибке вернём null.

```c
const uint8_t text[] = "A\0B";
FREObject value;
if (FRENewObjectFromUTF8((uint32_t)sizeof(text), text, &value) != FRE_OK ||
    FRESetContextActionScriptData(context, value) != FRE_OK)
{
    return NULL;
}
return value;
```

[Следующий вызов](FREGETCONTEXTACTIONSCRIPTDATA.ru.md) может прочитать все три
байта содержимого. Для сброса сохранённой копии вызовите
`FRESetContextActionScriptData(context, NULL)` и проверьте результат `FRE_OK`.
Вручную освобождать память не нужно.

[Объявление](../include/flashvm/fre.h) · [Реализация](../src/capi/fre_script_data.cpp) · [Справка AIR](https://docs.ruffle.rs/en_US/air/extensions/WS29f3309f46569b4e-4cb623c712ab5e02628-7fff.html)
