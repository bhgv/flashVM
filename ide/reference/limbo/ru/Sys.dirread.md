# Sys.dirread

[English](../en/Sys.dirread.md)

Прочитать следующую порцию из последовательного курсора открытого каталога.

## Синтаксис

```limbo
dirread: fn(fd: ref FD): (int, array of Dir);
```

## Параметры

- `fd` — [FD](Sys.FD.md) каталога, открытого с `Sys->OREAD`. Для следующих порций используйте тот же дескриптор.

## Результат и ошибки

Возвращает `(count, entries)` с количеством записей [Dir](Sys.Dir.md) до 32 за вызов DisVM. `(0, nil)` означает EOF. `(-1, nil)` сообщает об отказе. Перечисление пропускает точечные записи и может видеть параллельные изменения. После ошибки откройте каталог заново, чтобы повторить обход.

## Доступность

Штатный интерфейс Inferno Limbo Sys. Указанные режимы и результаты относятся к DisVM в поставке DesktopIDE.

## Пример

Подключите `include "sys.m";` и загрузите `sys := load Sys Sys->PATH;` в `init()` перед этим кодом. Пример перечисляет первую порцию текущего каталога.

```limbo
fd := sys->open(".", Sys->OREAD);
if(fd != nil) {
    (count, entries) := sys->dirread(fd);
    for(i := 0; i < count; i++) {
        sys->print("%s\n", entries[i].name);
    }
    fd = nil;
}
```

[Sys.open](Sys.open.md) · [Sys.Dir](Sys.Dir.md) · [Контракт DisVM](../../../../disVM/runtime/FILESYSTEM.md) · [Реализация](../../../../disVM/runtime/filesystem_sys.c) · [Официальный справочник](https://inferno-os.org/inferno/man/2/sys-stat.html)
