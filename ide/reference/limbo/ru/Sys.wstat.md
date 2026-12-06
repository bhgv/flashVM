# Sys.wstat

[English](../en/Sys.wstat.md)

Применить изменение метаданных к пути. Встроенный DisVM поддерживает обычное переименование внутри одного каталога.

## Синтаксис

```limbo
wstat: fn(s: string, d: Dir): int;
```

## Параметры

- `s` — Путь исходной записи в пространстве имён вызывающего.
- `d` — Скопируйте `Sys->nulldir` и запишите в `name` новое имя без пути. Используйте одно имя внутри исходного каталога.

## Результат и ошибки

Возвращает `0` после переименования внутри каталога и `-1` с причиной при отказе. Существующая запись назначения сохраняется. Встроенному адаптеру нужен нативный провайдер с поддержкой операции. Изменения остальных метаданных относятся к более широкому интерфейсу Inferno и недоступны через встроенный адаптер.

## Доступность

Штатный интерфейс Inferno Limbo Sys. Указанные режимы и результаты относятся к DisVM в поставке DesktopIDE.

## Пример

Подключите `include "sys.m";` и загрузите `sys := load Sys Sys->PATH;` в `init()` перед этим кодом. Используйте записываемый нативный каталог с обоими свободными именами. Успешное переименование выведет `rename 0`.

```limbo
fd := sys->create("reference-before.txt", Sys->OWRITE | Sys->OEXCL, 8r666);
if(fd == nil) {
    sys->print("create: %r\n");
    return;
}
fd = nil;
update := Sys->nulldir;
update.name = "reference-after.txt";
result := sys->wstat("reference-before.txt", update);
if(result == 0) {
    sys->remove(update.name);
} else {
    sys->print("rename: %r\n");
    sys->remove("reference-before.txt");
}
sys->print("rename %d\n", result);
```

[Sys.Dir](Sys.Dir.md) · [Sys.stat](Sys.stat.md) · [Контракт DisVM](../../../../disVM/runtime/NAMESPACE-REMOVE.md) · [Реализация](../../../../disVM/runtime/vfs/wstat.c) · [Официальный справочник](https://inferno-os.org/inferno/man/2/sys-stat.html)
