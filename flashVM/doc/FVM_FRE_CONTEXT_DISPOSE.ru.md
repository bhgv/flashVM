# fvm_fre_context_dispose

**0.3112 · ExtensionContext.call.** Для экземпляра из AS3 неизвестная функция или неправильное имя, включая встроенный ноль, дают ArgumentError. После dispose и при недействительном токене результата возникает Error. У этих исключений errorID равен 0. Закрытая метка принадлежит функции, поэтому правило сохраняется после сборки мусора и при вызове сохранённой ссылки с другим получателем. Указатель на уничтоженный контекст не нужен. [Адаптер AVM2](../src/avm2/native_lease_call.cpp) сохраняет ошибки памяти, неподдерживаемых данных и лимитов выполнения. Для объектов, созданных хостом, и прямых вызовов через [fvm_function_invoke](../include/flashvm/function.h#L79) действуют коды C API. [Тест](../tests/fre_air.cpp) проверяет SWF 44, 50 и 51 в обоих режимах.

**0.3100 · Срок действия экспорта.** Хост может передать [диспетчер](FVM_FRE_CONTEXT_DISPATCHER.ru.md) или [именованную функцию](FVM_FRE_CONTEXT_FUNCTION.ru.md) через [брокер функций](REMOTE_FUNCTIONS.ru.md). Передавайте только необходимые полномочия. Диспетчер открывает доступ ко всей таблице. Обработчик работает в потоке брокера с исходной кучей. Токены FRE и указатели хоста остаются на источнике. Перед чтением очереди событий или [закрытием контекста](FVM_FRE_CONTEXT_DISPOSE.ru.md) верните кучу вызовом `fvm_context_function_serve(owner, 0)`. Закрытие контекста снимает его корни в брокере. Пока брокер доступен, вызовы старых прокси возвращают [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49). После остановки брокера возможна ошибка транспорта.

[English](FVM_FRE_CONTEXT_DISPOSE.md) · [Адаптер FRE](FRE_ADAPTER.ru.md) · [Заголовок](../include/flashvm/fre.h) · [Реализация](../src/capi/fre_context.cpp)

Завершите [контекст](FVM_FRE_CONTEXT_CREATE.ru.md) после возврата всех
его вызовов. Операция отзывает все выданные функции до запуска
необязательного финализатора контекста.

```c
#include "flashvm/fre.h"

FVM_Result fvm_fre_context_dispose(FVM_FREContext *context);
```

Линковка с `flashvm`. Это интерфейс хоста для доверенных обработчиков на уровне
исходников. Вызов синхронный в потоке владельца, без переключения потока,
флагов и отмены.

Передайте ненулевой дескриптор `context`, которым владеет хост.
Во время финализации нативные данные контекста остаются доступны через
[FREGetContextNativeData](FREGETCONTEXTNATIVEDATA.ru.md).
Сохраняйте код обработчиков, functionData и нативные ресурсы до возврата.
Даже отдельно закреплённые [функции](FVM_FRE_CONTEXT_FUNCTION.ru.md) теряют
доступ к нативному коду, пока сами объекты ещё живут в VM. Прямой вызов
после отзыва возвращает [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49).

[FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) означает нулевой дескриптор или занятость, включая
активные вызовы обработчиков. При занятости дескриптор сохраняется. Повторите
операцию в потоке владельца после возврата этих вызовов. При [FVM_OK](../include/flashvm/flashvm.h#L44) срок
действия дескриптора завершается. При [FVM_ERROR](../include/flashvm/flashvm.h#L45) из-за исключения финализатора
**дескриптор также уничтожен**. Не повторяйте операцию с таким указателем
и не используйте его. Хост завершает все контексты до
[закрытия расширения](FVM_FRE_EXTENSION_CLOSE.ru.md).

Если уничтожение VM уже отсоединило владельца, контекст всё равно следует
освободить. При уничтожении VM нативные финализаторы не вызываются. Для
очистки остаётся только дескриптор хоста. Указатели на объекты VM уже
недействительны.

## Пример

Передайте адрес действующего дескриптора контекста. Обнулите его при любом
из двух результатов, уничтожающих контекст. Если обработчик ещё активен,
сохраните указатель и отложите очистку до возврата обработчика.

```c
FVM_Result dispose_counter(FVM_FREContext **context)
{
    FVM_Result status = fvm_fre_context_dispose(*context);
    if (status == FVM_OK || status == FVM_ERROR)
    {
        *context = NULL;
    }
    return status;
}
```

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_context_function_serve` | function | [include/flashvm/capability.h:80](../include/flashvm/capability.h#L80) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_fre_context_dispose` | function | [include/flashvm/fre.h:121](../include/flashvm/fre.h#L121) |
| `FVM_FREContext` | struct | [src/capi/fre_context_private.hpp:53](../src/capi/fre_context_private.hpp#L53) |
| `fvm_function_invoke` | function | [include/flashvm/function.h:79](../include/flashvm/function.h#L79) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
