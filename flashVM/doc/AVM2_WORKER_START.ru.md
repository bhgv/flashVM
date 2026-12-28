# Worker.start

[English](AVM2_WORKER_START.md) · [Стандартные Worker](AVM2_STANDARD_WORKERS.ru.md) · [Реализация](../src/avm2/standard_worker_launch.cpp)

Доступно для AS3 FP11.4/SWF17 в поддерживаемом контексте.

```actionscript
start():void
```

Без аргументов и возвращаемого значения. Первичный вызывающий асинхронно запускает NEW дочерний Worker. Повторный запуск, запуск первичного или запуск из дочернего — IllegalOperationError 1511. Сбой выделения потока возвращает служба исполнения. По окончании запуска фаза running; опрашивайте workerState.

Вызов из допустимого скрипта (объявления объектов см. в общей справке):

```actionscript
w.start();
```

[Тест](../tests/avm2_standard_workers.cpp) · [Ограничения и время жизни](AVM2_STANDARD_WORKERS.ru.md#архитектура-время-жизни-и-лимиты).
