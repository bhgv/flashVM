# Worker.setSharedProperty

[English](AVM2_WORKER_SET_SHARED.md) · [Стандартные Worker](AVM2_STANDARD_WORKERS.ru.md) · [Реализация](../src/avm2/standard_worker_properties.cpp)

Доступно для AS3 FP11.4/SWF17 в поддерживаемом контексте.

```actionscript
setSharedProperty(key:String, value:*):void
```

Копирует key и отделённое value в целевой ID. Поддерживаются undefined, null, Boolean, Number, строки с длиной, включая NUL, [AMF3 без callback и прямые ID MessageChannel](AVM2_MESSAGE_CHANNEL.ru.md). Неподдерживаемые нативные объекты/метаданные отклоняются; неверные ключ/значение — ArgumentError 2004. До 65536 байт на строку/ключ или пакет AMF3, 64 ключа на Worker; замена не занимает новую запись. При нехватке ресурса OUT_OF_MEMORY, старая запись сохраняется. Без результата.

Вызов из допустимого скрипта (объявления объектов см. в общей справке):

```actionscript
w.setSharedProperty("payload", 42);
```

[Тест](../tests/avm2_standard_workers.cpp) · [Ограничения и время жизни](AVM2_STANDARD_WORKERS.ru.md#архитектура-время-жизни-и-лимиты).
