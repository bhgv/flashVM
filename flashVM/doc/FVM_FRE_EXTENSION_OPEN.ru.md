# fvm_fre_extension_open

Для [фабрики AIR](FVM_FRE_EXTENSION_PUBLISH.ru.md) копируется ID длиной от 1 до 1024 байт. Хост задаёт положительный лимит живых экземпляров AS3. При исчерпании лимита создание возвращает null без входа в инициализатор. [Тесты](../tests/fre_air.cpp) проверяют отказ, завершение и повторное использование места.

[fvm_fre_extension_open_ane](FVM_FRE_EXTENSION_OPEN_ANE.ru.md) связывает проверенную пару библиотек ANE с обработчиками хоста.

[English](FVM_FRE_EXTENSION_OPEN.md) · [Адаптер FRE](FRE_ADAPTER.ru.md) · [Заголовок](../include/flashvm/fre.h) · [Реализация](../src/capi/fre_context.cpp)

Вызов связывает переданные хостом обработчики с одним действующим владельцем
FlashVM. Адаптер рассчитан на подключение доверенного нативного кода на уровне
исходников. Поиск ANE, доступ к файлам, динамическая линковка и проверка
двоичной совместимости не выполняются. [Чтение библиотеки ANE](FVM_ANE_READ_LIBRARY.ru.md)
само по себе не открывает расширение.

```c
#include "flashvm/fre.h"

FVM_Result fvm_fre_extension_open(FVM_Context *owner, FREInitializer initializer,
    FREFinalizer finalizer, FVM_FREExtension **out);
```

Линковка с `flashvm`. Это интерфейс хоста для доверенных обработчиков на уровне
исходников. Вызов синхронный в потоке владельца, без переключения потока,
флагов и отмены.

Передайте действующий контекст VM в `owner` и инициализатор расширения
в `initializer`. Инициализатор получает записываемые поля для нативных
данных extensionData, обязательного инициализатора контекста и необязательного
финализатора контекста. extensionData может быть NULL. Необязательный
`finalizer` отвечает за всё расширение и освобождает extensionData после
завершения всех экземпляров. Финализатор отдельного контекста инициализатор
передаёт независимо.

В `out` передайте ненулевой адрес записываемой переменной. При [FVM_OK](../include/flashvm/flashvm.h#L44) хост
владеет полученным непрозрачным расширением. Код обработчиков и нативное
состояние должны жить до завершения явного
[fvm_fre_extension_close](FVM_FRE_EXTENSION_CLOSE.ru.md). Каждый экземпляр
создавайте через [fvm_fre_context_create](FVM_FRE_CONTEXT_CREATE.ru.md).
Уничтожение VM отсоединяет расширение без вызова нативных финализаторов.
После этого хост всё равно должен освободить каждый экземпляр и затем
закрыть расширение.

[FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) означает неверные аргументы хоста или занятость владельца.
[FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) возвращается, если инициализатор не передал функцию создания
контекста. [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) означает отказ выделения памяти. Исключение
обработчика даёт [FVM_ERROR](../include/flashvm/flashvm.h#L45). При отказе прежний выход сохраняется, а нового
дескриптора для закрытия нет.
Если открытие прервалось после входа в инициализатор, адаптер вызывает
переданный финализатор расширения с текущим значением extensionData.
Предусмотрите в нём очистку частично созданного состояния, включая NULL.

## Пример

Расширение не хранит нативного состояния, поэтому оба финализатора равны
NULL. Функция counter_init определена в [примере контекста](FVM_FRE_CONTEXT_CREATE.ru.md).
Примеры можно объединить в одном исходнике C с заголовком выше.
Передайте в open_counter владельца и адрес новой переменной расширения.

```c
void counter_init(void *, const uint8_t *, FREContext,
    uint32_t *, const FRENamedFunction **);

static void initialize(void **data, FREContextInitializer *init,
    FREContextFinalizer *finish)
{
    *data = NULL;
    *init = counter_init;
    *finish = NULL;
}

FVM_Result open_counter(FVM_Context *owner, FVM_FREExtension **extension)
{
    return fvm_fre_extension_open(owner, initialize, NULL, extension);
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
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_fre_context_create` | function | [include/flashvm/fre.h:101](../include/flashvm/fre.h#L101) |
| `fvm_fre_extension_close` | function | [include/flashvm/fre.h:128](../include/flashvm/fre.h#L128) |
| `fvm_fre_extension_open` | function | [include/flashvm/fre.h:63](../include/flashvm/fre.h#L63) |
| `fvm_fre_extension_open_ane` | function | [include/flashvm/fre.h:93](../include/flashvm/fre.h#L93) |
| `FVM_FREExtension` | struct | [src/capi/fre_context_private.hpp:16](../src/capi/fre_context_private.hpp#L16) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
