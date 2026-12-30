# API FRE · События состояния

[English](fre-c-api-status.md) · [Курс](fre-c-start.ru.md) · [API](fre-c-api-context.ru.md)

![Каждое событие из очереди получает либо хост в виде копии, либо AVM2 как StatusEvent](images/fre-c-api-status.svg)

Компонуйте с `flashvm`. У каждого контекста своя очередь FIFO. Отправитель передаёт токен обработчика. Получатель работает с экземпляром хоста. При постановке в очередь ActionScript в потоке отправителя не вызывается.

```c
#include "flashvm/fre.h"

FREResult FREDispatchStatusEventAsync(FREContext context,
    const uint8_t *code, const uint8_t *level);
FVM_Result fvm_fre_context_poll_status(FVM_FREContext *context, FVM_FREStatus *out);
FVM_Result fvm_fre_context_dispatch_status(FVM_FREContext *context, FVM_Object *target);
```

## Отправитель в любом потоке

**[FREDispatchStatusEventAsync](../../flashVM/doc/FREDISPATCHSTATUSEVENTASYNC.ru.md)** принимает действующий `FREContext` и два поля UTF-8 с завершающим нулём. Каждое вмещает 4096 байтов до первого нуля. Сохраняйте доступ к данным до возврата. `FRE_OK` означает, что поля скопированы. Доставка этим ещё не подтверждена.

```c
#include "flashvm/fre.h"

FREResult ready(FREContext token)
{
    return FREDispatchStatusEventAsync(token,
        (const uint8_t *)"meter.ready", (const uint8_t *)"info");
}
```

При передаче токена рабочему потоку используйте синхронизацию. Токен действует с момента входа в инициализатор контекста и не удерживает экземпляр. Нулевой аргумент, устаревший токен, неверный UTF-8, превышение длины, начавшаяся финализация контекста или отсоединение VM дают `FRE_INVALID_ARGUMENT`. Когда ждут уже 64 события, отправитель получит `FRE_INSUFFICIENT_MEMORY`. Ранее принятые сообщения останутся в очереди. При отказе запись не добавляется. Решите, нужно ли повторить отправку позже или сообщить о потере.

## Получатель в свободном потоке владельца

**[poll_status](../../flashVM/doc/FVM_FRE_CONTEXT_POLL_STATUS.ru.md)** копирует старейшее событие в доступный для записи `out`. В каждом поле `FVM_FREStatus` есть место для 4096 байтов и завершающего нуля. Копия переживёт освобождение контекста. При отказе выход не меняется. См. [пример для хоста](fre-c-notify.ru.md).

**[dispatch_status](../../flashVM/doc/FVM_FRE_CONTEXT_DISPATCH_STATUS.ru.md)** синхронно доставляет старейшее событие диспетчеру AVM2 EventDispatcher из той же VM. Удерживайте его от сборки мусора. Скрипт получает StatusEvent типа `status` с исходными code и level. Слушатель может закрыть контекст. Перед следующей доставкой снова проверьте владение.

Обе функции на пустой очереди возвращают `FVM_NOT_FOUND`. Ошибка получателя, занятость или отсоединение экземпляра дают `FVM_INVALID_ARGUMENT` до извлечения. Даже при отсутствии слушателей успешная доставка даёт `FVM_OK`. После извлечения ошибка создания события или слушателя передаётся хосту без возврата события в очередь.

## Проверьте порядок

Отправьте одно `meter.ready`. Прочитайте его через poll, затем вызовите dispatch с действующим получателем. Ожидаются `FVM_OK` и `FVM_NOT_FOUND`. Повторите опыт, сначала вызвав dispatch с неподходящим получателем. Теперь poll должен вернуть событие. Сравните [многопоточный тест](../../flashVM/tests/fre_status.cpp) и [тест доставки в AVM2](../../flashVM/tests/fre_status_avm2.cpp).

[Назад](fre-c-api-values.ru.md) · [К началу](fre-c-start.ru.md)
