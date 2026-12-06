# gc.state

[English](../en/gc.state.md)

Прочитать сохранённый режим сборки текущего контекста.

## Синтаксис

```actionscript
gc.state():Number
```

## Результат и ошибки

Возвращает целое от `-100` до `100` или `101` при приостановленной автоматической сборке. Однократный `gc.mode(102)` сохраняет это значение.

## Доступность

Расширение FlashVM для AS1/AS2. DisVM необязательна. При встраивании в C пространства имён потоков и каналов подключает `fvm_extensions_install`.

## Пример

После полной сборки выводится `true`. Прежний режим остаётся в силе.

```actionscript
var previous = gc.state();
gc.mode(102);
trace(!(gc.state() - previous));
```

[gc.mode](gc.mode.md) · [gc.collect](gc.collect.md) · [Руководство по реализации](../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.ru.md) · [Реализация](../../../flashVM/src/gc/mark_sweep/api.cpp)
