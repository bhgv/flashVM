# Worker.terminate

[English](AVM2_WORKER_TERMINATE.md) · [Стандартные Worker](AVM2_STANDARD_WORKERS.ru.md) · [Реализация](../src/avm2/standard_worker_launch.cpp)

Доступно для AS3 FP11.4/SWF17 в поддерживаемом контексте.

```actionscript
terminate():Boolean
```

Без аргументов. Запрашивает кооперативную отмену; true означает принят новый запрос, а не завершение join. false для первичного, незапущенного, завершённого или уже останавливаемого worker. Владелец выполняет join завершённых потоков, без принудительного завершения ОС. Проверяйте state/workerState.

Вызов из допустимого скрипта (объявления объектов см. в общей справке):

```actionscript
if (w.terminate()) trace("stop requested");
```

[Тест](../tests/avm2_standard_workers.cpp) · [Ограничения и время жизни](AVM2_STANDARD_WORKERS.ru.md#архитектура-время-жизни-и-лимиты).
