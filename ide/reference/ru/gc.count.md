# gc.count

[English](../en/gc.count.md)

Прочитать число объектов, принадлежащих текущему контексту VM.

## Синтаксис

```actionscript
gc.count():Number
```

## Результат и ошибки

Возвращает неотрицательное целое без запуска сборки. Сюда входят выделенные объекты, которые могут освободиться при следующей сборке. Число освобождённых за проход возвращает [gc.collect](gc.collect.md).

## Доступность

Расширение FlashVM для AS1/AS2. DisVM необязательна. При встраивании в C пространства имён потоков и каналов подключает `fvm_extensions_install`.

## Пример

В счёт входят объекты, уже подключённые в контексте ролика.

```actionscript
trace(gc.count());
```

[gc.collect](gc.collect.md) · [gc.state](gc.state.md) · [Руководство по реализации](../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.ru.md) · [Реализация](../../../flashVM/src/gc/mark_sweep/api.cpp)
