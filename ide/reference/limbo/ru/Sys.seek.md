# Sys.seek

[English](../en/Sys.seek.md)

Переместить байтовый курсор открытого файла относительно указанного начала отсчёта.

## Синтаксис

```limbo
seek: fn(fd: ref FD, off: big, start: int): big;
```

## Параметры

- `fd` — Действительный [Sys.FD](Sys.FD.md) с подходящим режимом доступа. Сохраняйте ссылку на время операции.
- `off` — Знаковое смещение `big` в байтах. В DisVM оно должно помещаться в нативный знаковый диапазон хоста.
- `start` — `Sys->SEEKSTART` (0) считает от начала, `Sys->SEEKRELA` (1) — от текущего курсора, `Sys->SEEKEND` (2) — от конца файла.

## Результат и ошибки

Возвращает итоговую позицию в байтах как `big` или `big -1` при ошибке. Каталог, поток без перемещения или недопустимая итоговая позиция дают отказ. Ссылка `nil` вызывает исключение. Читатели одного открытого дескриптора разделяют его курсор.

## Доступность

Штатный интерфейс Inferno Limbo Sys. Указанные режимы и результаты относятся к DisVM в поставке DesktopIDE.

## Пример

Подключите `include "sys.m";` и загрузите `sys := load Sys Sys->PATH;` в `init()` перед этим кодом. У обычного `notes.txt` позиция конца равна длине в байтах.

```limbo
fd := sys->open("notes.txt", Sys->OREAD);
if(fd == nil) {
    sys->print("open: %r\n");
    return;
}
position := sys->seek(fd, big 0, Sys->SEEKEND);
sys->print("end %bd\n", position);
fd = nil;
```

[Sys.read](Sys.read.md) · [Sys.fstat](Sys.fstat.md) · [Реализация](../../../../disVM/runtime/seek_sys.c) · [Официальный справочник](https://inferno-os.org/inferno/man/2/sys-seek.html)
