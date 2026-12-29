# Стандартные AS3 Worker и WorkerDomain (FP11.4)

[English](AVM2_STANDARD_WORKERS.md) · [Роадмап R23](SWF13_3D_ROADMAP.ru.md) · [Допуски версий](SWF17_SUBSET.ru.md) · [C API потоков](../include/flashvm/worker.h)

FlashVM получил первую ограниченную реализацию стандартных классов
`flash.system.Worker`. Worker исполняет отдельный SWF в нативном потоке ОС
с собственной VM, контекстом, GC, глобальными переменными и доменом приложений.
Это не псевдоним расширений FlashVM Async, каналов Limbo или потоков C API.
Первичный контекст владеет группой; у каждого участника свои удерживаемые
представления общих идентификаторов. Управляемые указатели не передаются между кучами.

## Открытый API

| Трейт | Контракт |
| --- | --- |
| Worker.current, WorkerDomain.current | Статические свойства только для чтения, стабильные локальные Worker и WorkerDomain. |
| Worker.isSupported, WorkerDomain.isSupported | Статический Boolean только для чтения; true в первичном и стандартном дочернем контексте, false в отдельной задаче расширения FlashVM. |
| Worker.isPrimordial, Worker.state | Boolean и строка фазы только для чтения; первичный Worker всегда running. |
| WorkerState.NEW, RUNNING, TERMINATED | Неизменяемые строки `new`, `running`, `terminated`. |
| Event.WORKER_STATE | Неизменяемая строка `workerState`; доставка на локальный Worker при опросе владельца и изменении наблюдаемой фазы. |
| WorkerDomain.[createWorker](AVM2_WORKER_CREATE.ru.md), [listWorkers](AVM2_WORKER_LIST.ru.md) | Создание из копии SWF AVM2; снимок работающих Worker как Vector.&lt;Worker&gt;. |
| Worker.[start](AVM2_WORKER_START.ru.md), [terminate](AVM2_WORKER_TERMINATE.ru.md) | Асинхронный запуск и кооперативная остановка. |
| Worker.[setSharedProperty](AVM2_WORKER_SET_SHARED.ru.md), [getSharedProperty](AVM2_WORKER_GET_SHARED.ru.md) | Ограниченный перенос примитивов/AMF3 и ID каналов по строковому ключу с длиной. |
| Worker.[createMessageChannel](AVM2_WORKER_CREATE_CHANNEL.ru.md) | Создание направленного стандартного [MessageChannel](AVM2_MESSAGE_CHANNEL.ru.md). |

Прямое создание классов запрещено. Допуск FP11.4/SWF17 проверяет активного
вызывающего: старый фильм не получает новые трейты даже через объект нового
фильма или захваченное замыкание. Общая таблица имён используется компилятором
C99, но не является полным каталогом членов SDK.

## Архитектура, время жизни и лимиты

Успешное создание проверяет и сохраняет собственную копию канонического FWS;
исходный ByteArray можно сразу менять или собирать GC. Start создаёт отдельную
VM с эффективным профилем вызывающего и выбранным режимом исполнения,
без копирования userdata и регистрации callback хоста. Поток выполняет первый
кадр, следующие тики и опрос таймеров; ожидание около 5 мс, один измеренный
шаг времени ограничен 50 мс. Поверхность вывода, звук и камера не подключаются.
Привилегии приложения не выдаются.

Группа содержит до 16 идентификаторов, включая первичный, незапущенные и
завершённые. До успешной замены главного SWF или уничтожения контекста ID
не переиспользуются. Сумма ёмкостей удерживаемых образов и логических байтов ключей/значений/очередей
ограничена лимитом ByteArray. Максимум 64 свойства на Worker и 65536 байт на ключ
или строку, либо AMF3-пакет. До 64 стабильных ID каналов, до 64 пакетов на канал. Это лимиты FlashVM, а не исторические лимиты Adobe. У каждой VM
свой настроенный лимит памяти; общий лимит транспортного хранилища не
ограничивает сумму всех дочерних куч.

Нативные дескрипторы и общие записи защищены переносимым мьютексом. Опрос
и доставка событий происходят у владельца, без гостевых callback и join под
lock группы. Быстрые изменения состояния могут объединяться. Остановка
кооперативная (точки отмены бюджета исполнения и цикл тиков), не принудительное
завершение потока ОС. Заблокированный внешний нативный вызов может задержать
остановку. При успешной замене главного SWF и уничтожении запрашивается
остановка всех запущенных записей и выполняется join до освобождения группы.
Старые представления не обращаются к новой группе. Ошибка загрузки не удаляет группу.

## Пример и проверка

Первичный SWF17 с уже загруженным `swfBytes:ByteArray`:

```actionscript
import flash.system.Worker;
import flash.system.WorkerDomain;
import flash.events.Event;

var worker:Worker = WorkerDomain.current.createWorker(swfBytes);
if (worker != null) {
    worker.setSharedProperty("input", 42);
    worker.addEventListener(Event.WORKER_STATE, function(e:Event):void {
        trace(worker.state, worker.getSharedProperty("output"));
    });
    worker.start();
}
```

Инициализация дочернего SWF читает `Worker.current.getSharedProperty("input")`
и публикует ответ через `Worker.current.setSharedProperty("output", 84)`.
Это иллюстрация; исполняемый тест собирает оригинальные ABC родителя и потомка,
проверяет реальный обмен, события, отказ старому вызывающему, границы ресурсов,
GC, перезагрузку и отмену в обоих движках.

Запустить `flashvm_tests_avm2_standard_workers`. [Регрессия](../tests/avm2_standard_workers.cpp) ·
[Диспетчеризация](../src/avm2/standard_workers.cpp) · [Реестр](../src/avm2/standard_worker_group.cpp) ·
[Запуск](../src/avm2/standard_worker_launch.cpp) · [Транспорт](../src/avm2/standard_worker_properties.cpp).

## Открытые вопросы совместимости

Стандартный MessageChannel и копирование объектов AMF3 без гостевых callback реализованы в ограниченном подмножестве; см. [контракт канала](AVM2_MESSAGE_CHANNEL.ru.md). [Mutex/Condition FP11.5](AVM2_STANDARD_SYNC.ru.md) реализованы. [CAS локальной ByteArray](AVM2_BYTE_ARRAY_ATOMIC.ru.md) реализован; [Shareable ByteArray и межпоточный CAS](AVM2_BYTE_ARRAY_SHAREABLE.ru.md) реализованы в ограниченном подмножестве; оставшиеся сырые потребители, общие Worker-объекты, aliased/externalizable AMF и вложенные ID каналов открыты. Создаёт и запускает только первичный Worker; вложенный запуск
отклоняется. Ключ свойства должен быть строкой, произвольное приведение
гостевого объекта ещё не реализовано. Нужны исторические проверки деталей
остановки и событий/ошибок, SWF18–20 и реальных платформ/бэкендов.
Привилегии AIR и сам AIR не подразумеваются.

Исторический открытый контракт: [Worker](https://airsdk.dev/reference/actionscript/3.0/flash/system/Worker.html),
[WorkerDomain](https://airsdk.dev/reference/actionscript/3.0/flash/system/WorkerDomain.html).

Политика локального AVM2 — [fvm_context_set_avm2_local_sandbox](FVM_CONTEXT_SET_AVM2_LOCAL_SANDBOX.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_context_set_avm2_local_sandbox` | function | [include/flashvm/avm2_api_profile.h:62](../include/flashvm/avm2_api_profile.h#L62) |
<!-- source-links:end -->
