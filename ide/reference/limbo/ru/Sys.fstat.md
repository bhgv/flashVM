# Sys.fstat

[English](../en/Sys.fstat.md)

Прочитать метаданные объекта, открытого через дескриптор файла или каталога.

## Синтаксис

```limbo
fstat: fn(fd: ref FD): (int, Dir);
```

## Параметры

- `fd` — Действительный [FD](Sys.FD.md) от обычного открытия файла или каталога. Адаптер метаданных ожидает нативный файловый дескриптор.

## Результат и ошибки

Возвращает `(0, info)` при успехе и `(-1, emptyRecord)` при ошибке ввода-вывода. Причину показывает `%r`. Запрос сохраняет логические курсоры. Отображаемое имя может соответствовать имени при открытии. Запрос относится к открытому объекту, даже если исходный путь теперь разрешается иначе.

## Доступность

Штатный интерфейс Inferno Limbo Sys. Указанные режимы и результаты относятся к DisVM в поставке DesktopIDE.

## Пример

Подключите `include "sys.m";` и загрузите `sys := load Sys Sys->PATH;` в `init()` перед этим кодом. Используйте существующий `notes.txt`.

```limbo
fd := sys->open("notes.txt", Sys->OREAD);
if(fd != nil) {
    (status, info) := sys->fstat(fd);
    if(status == 0) {
        sys->print("open file: %bd bytes\n", info.length);
    }
    fd = nil;
}
```

[Sys.stat](Sys.stat.md) · [Sys.Dir](Sys.Dir.md) · [Контракт DisVM](../../../../disVM/runtime/FILESYSTEM.md) · [Реализация](../../../../disVM/runtime/filesystem_sys.c) · [Официальный справочник](https://inferno-os.org/inferno/man/2/sys-stat.html)
