# fvm_fre_context_function

[fvm_fre_context_object](FVM_FRE_CONTEXT_OBJECT.ru.md) · [fvm_fre_context_dispatcher](FVM_FRE_CONTEXT_DISPATCHER.ru.md)

[English](FVM_FRE_CONTEXT_FUNCTION.md) · [Адаптер FRE](FRE_ADAPTER.ru.md) · [Заголовок](../include/flashvm/fre.h) · [Реализация](../src/capi/fre_context.cpp)

Найдите запись контекста по имени и получите объект Function FlashVM.
Его можно передать вызывающему напрямую без публикации глобального имени.

```c
#include "flashvm/fre.h"

FVM_Result fvm_fre_context_function(FVM_FREContext *context,
    const char *name, size_t length, FVM_Object **out);
```

Линковка с `flashvm`. Это интерфейс хоста для доверенных обработчиков на уровне
исходников. Вызов синхронный в потоке владельца, без переключения потока,
флагов и отмены.

Передайте действующий [контекст](FVM_FRE_CONTEXT_CREATE.ru.md), точное имя
`name` в UTF-8 и длину `length` от 1 до 1 024 байтов. Учитывайте регистр,
не включайте в длину завершающий ноль. Нулевые байты внутри имени запрещены.
Байты должны оставаться доступными только до возврата. В `out` передайте
адрес отдельной записываемой переменной.

Первый успешный поиск создаёт частную
[отзываемую функцию](FVM_NATIVE_LEASE_CREATE.ru.md) и закрепляет объект
Function. Повторный поиск того же имени в этом контексте возвращает тот же
объект. Поиск не вызывает нативный обработчик. При [FVM_OK](../include/flashvm/flashvm.h#L44) в out записывается
заимствованный указатель на объект VM. Не освобождайте его и не снимайте
закрепление адаптера. Для хранения после
[освобождения контекста](FVM_FRE_CONTEXT_DISPOSE.ru.md) заранее выполните
собственный [fvm_gc_pin](../include/flashvm/gc.h#L60) и соответствующий
[fvm_gc_unpin](../include/flashvm/gc.h#L70) до уничтожения VM. Дополнительное закрепление сохраняет только
объект. После отзыва прямой вызов возвращает [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49). При уничтожении
владельца все указатели на объекты VM теряют силу.

[FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) означает, что записи с указанным именем нет.
[FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) означает неверные аргументы хоста, занятость или
отсоединённого владельца. [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) означает отказ выделения памяти.
При ошибке out сохраняется. У вызова функции собственный результат.

## Пример

Передайте [контекст счётчика](FVM_FRE_CONTEXT_CREATE.ru.md), действующего
владельца VM и адрес записываемого результата. Пять байтов имени count
выбирают обработчик. [fvm_function_invoke](../include/flashvm/function.h#L79)
передаёт два числа, поэтому при успехе обработчик возвращает Number 2.
Освободите контекст даже при ошибке поиска или вызова.

```c
#include "flashvm/function.h"

FVM_Result call_counter(FVM_Context *owner, FVM_FREContext *context,
    FVM_Value *result)
{
    FVM_Object *fn;
    FVM_Value args[2];
    FVM_Result status = fvm_fre_context_function(context, "count", 5, &fn);
    if (status != FVM_OK)
    {
        return status;
    }
    fvm_value_number(&args[0], 10);
    fvm_value_number(&args[1], 20);
    return fvm_function_invoke(owner, fn, NULL, 2, args, result);
}
```

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `fvm_fre_context_dispatcher` | function | [include/flashvm/fre.h:228](../include/flashvm/fre.h#L228) |
| `fvm_fre_context_function` | function | [include/flashvm/fre.h:111](../include/flashvm/fre.h#L111) |
| `fvm_fre_context_object` | function | [include/flashvm/fre.h:237](../include/flashvm/fre.h#L237) |
| `FVM_FREContext` | struct | [src/capi/fre_context_private.hpp:61](../src/capi/fre_context_private.hpp#L61) |
| `fvm_function_invoke` | function | [include/flashvm/function.h:79](../include/flashvm/function.h#L79) |
| `fvm_gc_pin` | function | [include/flashvm/gc.h:60](../include/flashvm/gc.h#L60) |
| `fvm_gc_unpin` | function | [include/flashvm/gc.h:70](../include/flashvm/gc.h#L70) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:235](../src/core/runtime.hpp#L235) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_Value` | struct | [include/flashvm/value.h:26](../include/flashvm/value.h#L26) |
| `fvm_value_number` | function | [include/flashvm/value.h:50](../include/flashvm/value.h#L50) |
<!-- source-links:end -->
