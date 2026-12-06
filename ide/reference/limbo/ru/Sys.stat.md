# Sys.stat

[English](../en/Sys.stat.md)

Прочитать метаданные пути в пространстве имён вызывающего.

## Синтаксис

```limbo
stat: fn(s: string): (int, Dir);
```

## Параметры

- `s` — Путь запрошенной записи. Относительные пути начинаются с рабочего каталога. NUL внутри пути недопустим.

## Результат и ошибки

Возвращает `(0, info)` при успехе, с полями [Sys.Dir](Sys.Dir.md). При ошибке пути или провайдера возвращает `(-1, emptyRecord)` и сохраняет диагностику. Проверьте статус перед использованием записи. Для объекта, уже открытого через дескриптор, используйте [fstat](Sys.fstat.md).

## Доступность

Штатный интерфейс Inferno Limbo Sys. Указанные режимы и результаты относятся к DisVM в поставке DesktopIDE.

## Пример

Подключите `include "sys.m";` и загрузите `sys := load Sys Sys->PATH;` в `init()` перед этим кодом. Подготовьте `notes.txt`, чтобы увидеть имя и 64-битную длину.

```limbo
(status, info) := sys->stat("notes.txt");
if(status == 0) {
    sys->print("%s %bd bytes\n", info.name, info.length);
} else {
    sys->print("stat: %r\n");
}
```

[Sys.fstat](Sys.fstat.md) · [Sys.Dir](Sys.Dir.md) · [Контракт DisVM](../../../../disVM/runtime/FILESYSTEM.md) · [Реализация](../../../../disVM/runtime/filesystem_sys.c) · [Официальный справочник](https://inferno-os.org/inferno/man/2/sys-stat.html)
