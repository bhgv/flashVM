# FREGetContextActionScriptData

**0.3104 · Общие данные.** На [объекте, выданном хостом](FVM_FRE_CONTEXT_OBJECT.ru.md), используйте `ctx.actionScriptData = value` или `ctx["actionScriptData"]`. [Чтение](FREGETCONTEXTACTIONSCRIPTDATA.ru.md) и [запись](FRESETCONTEXTACTIONSCRIPTDATA.ru.md) в FRE обращаются к тому же значению. Начальное значение null. Данные хоста и других контекстов независимы. Допустимы null, Boolean, Number, корректные строки UTF-8 явной длины и поддерживаемые локальные объекты FRE. Объект закрепляется с сохранением идентичности. Строка копируется вместе с внутренними нулями. Новое значение проверяется до освобождения старого. При неподдерживаемом типе или нехватке бюджета FRE сохраняются прежние данные. После закрытия контекста сохранённые ссылки теряют доступ.

[English](FREGETCONTEXTACTIONSCRIPTDATA.md) · [Адаптер FRE](FRE_ADAPTER.ru.md) · [Запись или сброс значения](FRESETCONTEXTACTIONSCRIPTDATA.ru.md)

Прочитать Number, Boolean, String, null или допущенный локальный объект, сохранённый в контексте расширения. Примитив копируется; объект сохраняет идентичность и закрепляется GC. После уничтожения VM слот объекта становится null. Нативный указатель хранится независимо.

```c
#include "flashvm/fre.h"

FREResult FREGetContextActionScriptData(FREContext context, FREObject *out);
```

Линковка с `flashvm`. Вызывайте синхронно из инициализатора контекста, функции
расширения или финализатора контекста. Используйте именно тот `context`,
который передан активному обработчику в данном потоке. При
[явном освобождении контекста](FVM_FRE_CONTEXT_DISPOSE.ru.md) финализатор
сохраняет доступ даже после уничтожения VM. В `out` передайте ненулевой
указатель на записываемую переменную типа `FREObject`.

При `FRE_OK` в `*out` записывается NULL для значения null ActionScript,
в том числе сразу после создания контекста или сброса. Для любого другого
значения каждое чтение создаёт новый дескриптор текущего вызова. Из
[бюджета вызова](FRE_ADAPTER.ru.md) расходуется размер одного [`FVM_Value`](../include/flashvm/value.h#L26),
а для String дополнительно учитываются байты UTF-8 с завершающим нулём.
Используйте дескриптор в этом обработчике или верните его. Не освобождайте
его и не сохраняйте для других вызовов. Чтение сохраняет значение в контексте.

При ошибке `*out` не меняется. Если в этом потоке нет активного контекста,
возвращается `FRE_WRONG_THREAD`. Внутри обработчика нулевой или чужой контекст
либо нулевой указатель на результат дают `FRE_INVALID_ARGUMENT`. При отказе
выделения памяти или нехватке остатка бюджета возвращается
`FRE_INSUFFICIENT_MEMORY`. Выдача дескриптора может ненадолго задержаться
из-за блокировки реестра. Исчерпание идентификаторов даёт `FRE_ILLEGAL_STATE`.

Пока в этом потоке [захвачен ByteArray](FREACQUIREBYTEARRAY.ru.md),
функция возвращает `FRE_ILLEGAL_STATE`.

Чтение объекта дополнительно расходует sizeof([FVM_Value](../include/flashvm/value.h#L26)) на независимый корень текущего кадра, поэтому уже выданный токен остаётся действителен даже после очистки слота внутри того же вызова. Если объект больше не удовлетворяет требованиям допуска, возвращается FRE_TYPE_MISMATCH.

## Пример

После [примера записи](FRESETCONTEXTACTIONSCRIPTDATA.ru.md) вызовем вторую
функцию расширения в том же контексте. Получим новый дескриптор и проверим
[длину и байты](FREGETOBJECTASUTF8.ru.md) перед возвратом String. При ошибке
чтения или несовпадении текста функция вернёт null.

```c
FREObject value;
const uint8_t *bytes;
uint32_t length;
if (FREGetContextActionScriptData(context, &value) != FRE_OK ||
    FREGetObjectAsUTF8(value, &length, &bytes) != FRE_OK ||
    length != 4 || bytes[0] != 'A' || bytes[1] != 0 ||
    bytes[2] != 'B' || bytes[3] != 0)
{
    return NULL;
}
return value;
```

Внутренний ноль входит в текст. Только последний байт завершает строку.
Вызов `strlen` вернул бы 1 и скрыл последнюю букву.

[Объявление](../include/flashvm/fre.h) · [Реализация](../src/capi/fre_script_data.cpp) · [Справка AIR](https://docs.ruffle.rs/en_US/air/extensions/WS29f3309f46569b4e6387539312ab5db80a1-8000.html)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Value` | struct | [include/flashvm/value.h:26](../include/flashvm/value.h#L26) |
<!-- source-links:end -->
