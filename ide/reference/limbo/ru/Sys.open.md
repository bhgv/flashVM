# Sys.open

[English](../en/Sys.open.md)

Открыть существующий файл или каталог в пространстве имён вызывающего.

## Синтаксис

```limbo
open: fn(s: string, mode: int): ref FD;
```

## Параметры

- `s` — Путь существующей записи. Относительный путь использует рабочий каталог и привязки пространства имён вызывающего.
- `mode` — Режим открытия. DisVM принимает `Sys->OREAD` (0), `Sys->OWRITE` (1) или `Sys->ORDWR` (2). У нативного режима чтения и записи общая позиция с нуля. Для перечисления каталога используйте чтение.

## Результат и ошибки

Возвращает действительный [FD](Sys.FD.md) либо `nil` при ошибке доступа, поиска или неподдерживаемом режиме. Сразу после отказа `%r` печатает диагностическое сообщение. При открытии существующего файла DisVM сохраняет его содержимое. Для создания используйте [Sys.create](Sys.create.md). Последняя ссылка закрывает дескриптор.

## Доступность

Штатный интерфейс Inferno Limbo Sys. Указанные режимы и результаты относятся к DisVM в поставке DesktopIDE.

## Пример

Подключите `include "sys.m";` и загрузите `sys := load Sys Sys->PATH;` в `init()` перед этим кодом. Запустите в каталоге с доступным для чтения `notes.txt`.

```limbo
fd := sys->open("notes.txt", Sys->OREAD);
if(fd == nil) {
    sys->print("open: %r\n");
    return;
}
sys->print("opened\n");
fd = nil;
```

[Sys.create](Sys.create.md) · [Sys.read](Sys.read.md) · [Контракт файлов DisVM](../../../../disVM/runtime/PROVIDER-EVENT-FILES.md) · [Реализация](../../../../disVM/runtime/host_runtime/system_entries.inc) · [Официальный справочник](https://inferno-os.org/inferno/man/2/sys-open.html)
