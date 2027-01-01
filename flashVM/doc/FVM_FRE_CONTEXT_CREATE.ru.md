# fvm_fre_context_create

**0.3111 · AIR 50/51.** Для активации через `ExtensionContext.loadExtension(id, null)` хост может заранее зарегистрировать [проверенный ANE](FVM_FRE_EXTENSION_DEFER_ANE.ru.md) или [обработчики FRE](FVM_FRE_EXTENSION_DEFER.ru.md). До активации createExtensionContext возвращает null, а [fvm_fre_context_create](../include/flashvm/fre.h#L101) возвращает [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49).

[English](FVM_FRE_CONTEXT_CREATE.md) · [Адаптер FRE](FRE_ADAPTER.ru.md) · [Заголовок](../include/flashvm/fre.h) · [Реализация](../src/capi/fre_context.cpp)

Вызов инициализирует один экземпляр расширения и проверяет всю таблицу
функций перед выдачей дескриптора хосту. У одного открытого расширения
может быть несколько независимых экземпляров.

```c
#include "flashvm/fre.h"

FVM_Result fvm_fre_context_create(FVM_FREExtension *extension,
    const char *type, FVM_FREContext **out);
```

Линковка с `flashvm`. Это интерфейс хоста для доверенных обработчиков на уровне
исходников. Вызов синхронный в потоке владельца, без переключения потока,
флагов и отмены.

Передайте действующее [расширение](FVM_FRE_EXTENSION_OPEN.ru.md) и адрес
отдельной записываемой переменной `out`. Необязательный `type` — строка UTF-8
длиной до 1 024 байтов без учёта завершающего нуля. NULL означает отсутствие
типа. Пустая строка передаёт ненулевой указатель на завершающий ноль. Храните
строку до возврата. Инициализатор получает extensionData, тип, непрозрачный
FREContext и записываемые поля count и table.
Чтобы связать нативное состояние с этим экземпляром, вызовите
[FRESetContextNativeData](FRESETCONTEXTNATIVEDATA.ru.md) в инициализаторе.

Допустимо вернуть ноль функций. Иначе нужен доступный для чтения массив
FRENamedFunction из count записей, максимум 4 096. У каждой записи должны
быть ненулевой обработчик и уникальное непустое имя в UTF-8 длиной до 1 024
байтов без учёта обязательного завершающего нуля. Храните массив и имена
до завершения создания. FlashVM копирует имена и записи обработчиков.
Код и указатели functionData принадлежат хосту и должны сохраняться до конца
финализатора контекста. Для functionData допустим NULL.

При [FVM_OK](../include/flashvm/flashvm.h#L44) хост получает контекст в своё владение. Получайте функции
[по имени с длиной](FVM_FRE_CONTEXT_FUNCTION.ru.md). Всегда
[освобождайте контекст](FVM_FRE_CONTEXT_DISPOSE.ru.md) перед закрытием
расширения, даже если VM уже уничтожена. Уничтожение VM не запускает
финализаторы автоматически.

[FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) означает ошибку аргументов хоста, неверный тип,
занятость расширения или отсоединённого владельца. [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48)
возвращается для более чем 4 096 записей, отсутствующей таблицы при ненулевом
count, нулевого обработчика, некорректного имени или повтора имени.
[FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) означает отказ выделения памяти, включая std::bad_alloc
в инициализаторе. Остальные исключения инициализатора дают [FVM_ERROR](../include/flashvm/flashvm.h#L45).
При ошибке out сохраняется. Если создание прервалось после входа
в инициализатор контекста, адаптер вызывает переданный финализатор
контекста для очистки частично созданного состояния. Если финализатор
выбросит исключение, результат изменится на [FVM_ERROR](../include/flashvm/flashvm.h#L45).

## Пример

[Пример открытия](FVM_FRE_EXTENSION_OPEN.ru.md) устанавливает counter_init.
Статическая таблица остаётся доступной после возврата инициализатора.
Обработчик через [FRENewObjectFromDouble](FRENEWOBJECTFROMDOUBLE.ru.md)
возвращает число аргументов либо NULL при ошибке преобразования. После
успешного открытия передайте в create_counter адрес новой переменной контекста.

```c
static FREObject count_args(FREContext context, void *data,
    uint32_t argc, FREObject argv[])
{
    FREObject value;
    (void)context;
    (void)data;
    (void)argv;
    if (FRENewObjectFromDouble((double)argc, &value) != FRE_OK)
    {
        return NULL;
    }
    return value;
}

void counter_init(void *data, const uint8_t *type, FREContext context,
    uint32_t *count, const FRENamedFunction **table)
{
    static const FRENamedFunction functions[] = {
        {(const uint8_t *)"count", NULL, count_args}
    };
    (void)data;
    (void)type;
    (void)context;
    *count = 1;
    *table = functions;
}

FVM_Result create_counter(FVM_FREExtension *extension, FVM_FREContext **context)
{
    return fvm_fre_context_create(extension, NULL, context);
}
```

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_fre_context_create` | function | [include/flashvm/fre.h:101](../include/flashvm/fre.h#L101) |
| `FVM_FREContext` | struct | [src/capi/fre_context_private.hpp:53](../src/capi/fre_context_private.hpp#L53) |
| `FVM_FREExtension` | struct | [src/capi/fre_context_private.hpp:16](../src/capi/fre_context_private.hpp#L16) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
