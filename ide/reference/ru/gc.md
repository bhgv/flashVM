# gc

[English](../en/gc.md)

Показывает состояние кучи объектов текущего контекста и меняет режим сборки. Сборщик следует за достижимыми ссылками и освобождает недостижимые циклы.

## Результат и ошибки

Используйте [count](gc.count.md) для снимка кучи, [mode](gc.mode.md) и [state](gc.state.md) для управления порогом выделений либо [collect](gc.collect.md) для синхронного полного прохода. При сборке могут выполняться финализаторы.

## Доступность

Расширение FlashVM для AS1/AS2. DisVM необязательна. При встраивании в C пространства имён потоков и каналов подключает `fvm_extensions_install`.

[gc.step](gc.step.md) · [metatable.attach](metatable.attach.md) · [Руководство по реализации](../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.ru.md) · [Реализация](../../../flashVM/src/gc/mark_sweep/api.cpp)
