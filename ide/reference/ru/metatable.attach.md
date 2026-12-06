# metatable.attach

[English](../en/metatable.attach.md)

Связать значение с метатаблицей текущего контекста.

## Синтаксис

```actionscript
metatable.attach(value:Object, table:Object):Object
metatable.attach(value:Object, null):Object
```

## Параметры

- `value` — Примитив или объект для присоединения метаданных.
- `table` — Объект этого же контекста. `null` или `undefined` снимает связь.

## Результат и ошибки

Возвращает исходное значение с новыми метаданными. При присоединении к примитиву присвойте результат. Обновление у объекта видно через все ссылки на него. Недопустимые таблицы и таблицы другого контекста приводят к ошибке.

## Доступность

Расширение FlashVM для AS1/AS2. DisVM необязательна. При встраивании в C пространства имён потоков и каналов подключает `fvm_extensions_install`.

## Пример

Выводит `px` из таблицы, присоединённой к примитиву.

```actionscript
var style = [];
style.unit = "px";
var value = metatable.attach(42, style);
var meta = metatable.get(value);
trace(meta.unit);
```

[metatable.get](metatable.get.md) · [metatable](metatable.md) · [Руководство по реализации](../../../flashVM/doc/FILE_CHANNELS.ru.md) · [Реализация](../../../flashVM/src/capi/extensions_c.cpp)
