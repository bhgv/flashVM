# Vfsnative.moduleinfo

[English](VFSNATIVE-MODULEINFO.md) · [Объявление](vfsnative.m#L173) · [Реализация](../runtime/vfs/module_info.c#L34) · [Обзор](../COMPILED-INTERFACES.ru.md)

## Синтаксис и параметры

```limbo
moduleinfo: fn(anchor: Scalarloadedanchor): array of byte;
```

Загрузите `Vfsnative` через `Vfsnative->PATH`. `anchor` — точная нативная связь, возвращённая `scalarloadanchor(path)`. Удерживайте её во время чтения. Декларация берётся из того же загруженного `Module`.

## Результат и время жизни

Возвращает новый локальный массив байтов с описанием или `nil`, если у anchor его нет. Модуль из образа-замены получает собственные метаданные. Старый снимок и anchor сохраняют прежний интерфейс. Копирование выполняется у текущего владельца без чтения Styx.

## Пример

```limbo
anchor := natives->scalarloadanchor("catalogue.dis");
info := natives->moduleinfo(anchor);
```

[См. также](VFSNATIVE-MODULEDECLARATION.ru.md) · [Запускаемый пример](../../lib/styxrpc/examples/disvm/embedded-interface/README.ru.md)
