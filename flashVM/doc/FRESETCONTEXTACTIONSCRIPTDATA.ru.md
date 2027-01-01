# FRESetContextActionScriptData

**0.3104 · Общие данные.** На [объекте, выданном хостом](FVM_FRE_CONTEXT_OBJECT.ru.md), используйте `ctx.actionScriptData = value` или `ctx["actionScriptData"]`. [Чтение](FREGETCONTEXTACTIONSCRIPTDATA.ru.md) и [запись](FRESETCONTEXTACTIONSCRIPTDATA.ru.md) в FRE обращаются к тому же значению. Начальное значение null. Данные хоста и других контекстов независимы. Допустимы null, Boolean, Number, корректные строки UTF-8 явной длины и поддерживаемые локальные объекты FRE. Объект закрепляется с сохранением идентичности. Строка копируется вместе с внутренними нулями. Новое значение проверяется до освобождения старого. При неподдерживаемом типе или нехватке бюджета FRE сохраняются прежние данные. После закрытия контекста сохранённые ссылки теряют доступ.

[English](FRESETCONTEXTACTIONSCRIPTDATA.md) · [Адаптер FRE](FRE_ADAPTER.ru.md) · [Чтение значения](FREGETCONTEXTACTIONSCRIPTDATA.ru.md)

Сохранить примитив или локальный объект ActionScript для следующих вызовов в том же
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

В `value` FlashVM принимает дескриптор Number, Boolean, String или уже допущенного локального Object, Array, Vector, ByteArray, BitmapData из текущего вызова. Передайте NULL для начального null. При `FRE_OK` примитив копируется, объект получает отдельное закрепление GC и сохраняет идентичность (не глубокая копия). Замена, сброс или освобождение контекста снимают закрепление. При уничтожении владельца слоты объектов очищаются до отсоединения, финализатор получает null. Примитивы по-прежнему доступны после отсоединения. Исходный токен истекает при возврате. Дополнительный расход бюджета: байты копии String с нулём либо sizeof([FVM_Value](../include/flashvm/value.h#L26)) для закрепления объекта.

При ошибке прежнее значение сохраняется. Если в этом потоке нет активного
контекста, возвращается `FRE_WRONG_THREAD`. Внутри обработчика нулевой или
чужой контекст даёт `FRE_INVALID_ARGUMENT`. Устаревший или чужой ненулевой
дескриптор значения даёт `FRE_INVALID_OBJECT`. При отказе выделения памяти
или нехватке остатка бюджета возвращается `FRE_INSUFFICIENT_MEMORY`.

Пока в потоке захвачен [ByteArray](FREACQUIREBYTEARRAY.ru.md) или BitmapData, функция возвращает `FRE_ILLEGAL_STATE`; после release объект можно сохранить.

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

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Value` | struct | [include/flashvm/value.h:26](../include/flashvm/value.h#L26) |
<!-- source-links:end -->
