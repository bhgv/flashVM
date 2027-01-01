# fvm_fre_context_dispatch_status

[fvm_fre_context_object](FVM_FRE_CONTEXT_OBJECT.ru.md) · [fvm_fre_context_dispatcher](FVM_FRE_CONTEXT_DISPATCHER.ru.md)

[English](FVM_FRE_CONTEXT_DISPATCH_STATUS.md) · [Адаптер FRE](FRE_ADAPTER.ru.md) · [Отправка](FREDISPATCHSTATUSEVENTASYNC.ru.md) · [Чтение](FVM_FRE_CONTEXT_POLL_STATUS.ru.md)

Доставляет одно нативное уведомление в виде StatusEvent для AVM2. Нужна
библиотека `flashvm`. Хост явно выбирает получателя и момент входа в
ActionScript. Автоматическая привязка к ExtensionContext AIR ещё открыта.

```c
#include "flashvm/fre.h"

FVM_Result fvm_fre_context_dispatch_status(FVM_FREContext *context,
    FVM_Object *target);
```

Передайте живой [контекст хоста](FVM_FRE_CONTEXT_CREATE.ru.md) в `context`
и закреплённый EventDispatcher AVM2 той же VM в `target`. Удерживайте
получателя до возврата. Вызывайте в потоке владельца вне обработчиков FRE.
Очередь общая с [poll](FVM_FRE_CONTEXT_POLL_STATUS.ru.md). Каждое уведомление
можно извлечь только один раз. Вызов не ждёт отправителя и не поддерживает
отмену. Слушатели выполняются синхронно и могут вызвать код приложения.

Ошибочный аргумент, занятый или отсоединённый контекст и неподходящий
получатель дают [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) до извлечения. Пустая очередь даёт
[FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49). Успех возвращает [FVM_OK](../include/flashvm/flashvm.h#L44) даже без слушателей. Тип события
`status`, свойства code и level содержат переданные отправителем строки
UTF-8. После извлечения ошибки создания или доставки возвращаются без
повторной отправки. Проверяйте результат перед следующим вызовом. Слушатели
могут изменить состояние приложения, включая закрытие контекста.

## Пример

Когда поток [отправил job.done](FREDISPATCHSTATUSEVENTASYNC.ru.md),
вызовите эту функцию при обновлении хоста. Заранее зарегистрируйте на
получателе слушателя StatusEvent.STATUS. Он получит code равный job.done
и level равный info.

```c
FVM_Result pump_once(FVM_FREContext *instance, FVM_Object *dispatcher)
{
    return fvm_fre_context_dispatch_status(instance, dispatcher);
}
```

Один вызов на обновление ограничивает число обработанных уведомлений за
этот шаг. Если очередь пуста, продолжайте цикл хоста. Не вызывайте poll
для предварительной проверки наличия события, так как он извлечёт его.

[Объявление](../include/flashvm/fre.h) · [Хост](../src/capi/fre_dispatch.cpp) · [AVM2](../src/avm2/fre_status.cpp) · [Пример и тест](../tests/fre_status_avm2.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_fre_context_dispatch_status` | function | [include/flashvm/fre.h:191](../include/flashvm/fre.h#L191) |
| `fvm_fre_context_dispatcher` | function | [include/flashvm/fre.h:200](../include/flashvm/fre.h#L200) |
| `fvm_fre_context_object` | function | [include/flashvm/fre.h:209](../include/flashvm/fre.h#L209) |
| `FVM_FREContext` | struct | [src/capi/fre_context_private.hpp:47](../src/capi/fre_context_private.hpp#L47) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:235](../src/core/runtime.hpp#L235) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
