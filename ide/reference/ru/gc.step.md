# gc.step

[English](../en/gc.step.md)

Запросить проверку порога сборки для текущего контекста.

## Синтаксис

```actionscript
gc.step():Number
```

## Результат и ошибки

Возвращает число освобождённых объектов или ноль, если проход пока не требуется. Порог зависит от [gc.mode](gc.mode.md). При приостановленной сборке проверка может оставить кучу без изменений. Для явного прохода используется [gc.collect](gc.collect.md).

## Доступность

Расширение FlashVM для AS1/AS2. DisVM необязательна. При встраивании в C пространства имён потоков и каналов подключает `fvm_extensions_install`.

## Пример

При успешной проверке выводится `true`, даже если проход не требовался.

```actionscript
var released = gc.step();
trace(!Math.max(0, 0 - released));
```

[gc.collect](gc.collect.md) · [gc.state](gc.state.md) · [Руководство по реализации](../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.ru.md) · [Реализация](../../../flashVM/src/gc/mark_sweep/api.cpp)
