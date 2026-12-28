# WorkerDomain.listWorkers

[English](AVM2_WORKER_LIST.md) · [Стандартные Worker](AVM2_STANDARD_WORKERS.ru.md) · [Реализация](../src/avm2/standard_workers.cpp)

Доступно для AS3 FP11.4/SWF17 в поддерживаемом контексте.

```actionscript
listWorkers():Vector.<Worker>
```

Без аргументов. Возвращает новый изменяемый типизированный вектор RUNNING ID из одного снимка под lock, включая первичный Worker. Элементы — стабильные локальные представления; изменения фаз не меняют вектор. Возможен отказ выделения. Доступно всем стандартным участникам.

Вызов из допустимого скрипта (объявления объектов см. в общей справке):

```actionscript
trace(WorkerDomain.current.listWorkers().length);
```

[Тест](../tests/avm2_standard_workers.cpp) · [Ограничения и время жизни](AVM2_STANDARD_WORKERS.ru.md#архитектура-время-жизни-и-лимиты).
