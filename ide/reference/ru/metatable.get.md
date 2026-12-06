# metatable.get

[English](../en/metatable.get.md)

Прочитать метатаблицу, присоединённую к примитиву или объекту.

## Синтаксис

```actionscript
metatable.get(value:Object):Object
```

## Параметры

- `value` — Значение, чью связь с метатаблицей нужно проверить.

## Результат и ошибки

Возвращает объект таблицы из того же контекста или `undefined`, если метатаблицы нет. Таблица при этом не копируется.

## Доступность

Расширение FlashVM для AS1/AS2. DisVM необязательна. При встраивании в C пространства имён потоков и каналов подключает `fvm_extensions_install`.

## Пример

После снятия связи поиск возвращает `undefined`.

```actionscript
var style = [];
style.unit = "px";
var value = metatable.attach("42", style);
value = metatable.attach(value, null);
trace(metatable.get(value));
```

[metatable.attach](metatable.attach.md) · [Руководство по реализации](../../../flashVM/doc/FILE_CHANNELS.ru.md) · [Реализация](../../../flashVM/src/capi/extensions_c.cpp)
