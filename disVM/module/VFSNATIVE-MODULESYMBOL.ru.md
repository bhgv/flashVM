# Vfsnative.modulesymbol

[English](VFSNATIVE-MODULESYMBOL.md) · [Объявление](vfsnative.m#L175) · [Реализация](../runtime/vfs/module_info.c#L106) · [Обзор](../COMPILED-INTERFACES.ru.md)

## Синтаксис и параметры

```limbo
modulesymbol: fn(info: array of byte, name: string): (int, string, int, string);
```

`info` — блок описания. `name` — точное имя Limbo с учётом регистра либо составное имя непосредственного члена ADT, например `Entry.Initial`. Сохраните массив неизменным во время вызова. Предел имени — 255 байт UTF-8.

## Результат и время жизни

Возвращает `(kind, declaration, encoding, value)`. ASCII-коды `'c'`, `'t'`, `'f'`, `'v'` и `'e'` обозначают константы, типы, функции, переменные или поля и исключения. Код `'i'`, `'b'`, `'y'`, `'f'` или `'s'` указывает формат скаляра. Ноль означает отсутствие скаляра. Значение содержит точную запись числа или строку Limbo. Для составного имени декларация может содержать весь ADT. Отсутствующая или некорректная запись даёт `(0, nil, 0, nil)`. Поиск и копирование выполняются локально.

## Пример

```limbo
(kind, declaration, encoding, value) := natives->modulesymbol(info, "Entry.Initial");
```

[См. также](VFSNATIVE-MODULEDECLARATION.ru.md) · [Запускаемый пример](../../lib/styxrpc/examples/disvm/embedded-interface/README.ru.md)
