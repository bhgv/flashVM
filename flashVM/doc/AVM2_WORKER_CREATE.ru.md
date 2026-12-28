# WorkerDomain.createWorker

[English](AVM2_WORKER_CREATE.md) · [Стандартные Worker](AVM2_STANDARD_WORKERS.ru.md) · [Реализация](../src/avm2/standard_worker_launch.cpp)

Доступно для AS3 FP11.4/SWF17 в поддерживаемом контексте.

```actionscript
createWorker(swf:ByteArray, giveAppPrivileges:Boolean = false):Worker
```

Создаёт NEW Worker из полной проверенной копии swf; position и последующие изменения не влияют. giveAppPrivileges игнорируется (права не выдаются). При лимите 16 ID возвращает null; неверный SWF — ArgumentError 2004, неверный тип — TypeError 1034, вложенное создание — IllegalOperationError 1511; нехватка памяти — OUT_OF_MEMORY. Создаёт только первичный контекст; не запускает.

Вызов из допустимого скрипта (объявления объектов см. в общей справке):

```actionscript
var w:Worker = WorkerDomain.current.createWorker(swfBytes);
```

[Тест](../tests/avm2_standard_workers.cpp) · [Ограничения и время жизни](AVM2_STANDARD_WORKERS.ru.md#архитектура-время-жизни-и-лимиты).
