# Worker.getSharedProperty

[English](AVM2_WORKER_GET_SHARED.md) · [Стандартные Worker](AVM2_STANDARD_WORKERS.ru.md) · [Реализация](../src/avm2/standard_worker_properties.cpp)

Доступно для AS3 FP11.4/SWF17 в поддерживаемом контексте.

```actionscript
getSharedProperty(key:String):*
```

Возвращает копию примитива или AMF3, либо локальный объект MessageChannel из записи целевого Worker; отсутствующий ключ даёт undefined. Неверный/нестроковый ключ или больше 65536 байт — ArgumentError 2004. Lock только на время отделённого копирования; декодированный результат принадлежит вызывающему контексту. Ошибка памяти/бюджета явная; указателя чужой кучи нет.

Вызов из допустимого скрипта (объявления объектов см. в общей справке):

```actionscript
trace(Worker.current.getSharedProperty("payload"));
```

[Тест](../tests/avm2_standard_workers.cpp) · [Ограничения и время жизни](AVM2_STANDARD_WORKERS.ru.md#архитектура-время-жизни-и-лимиты).
