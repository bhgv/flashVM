# Sys.create

[English](../en/Sys.create.md)

Создать файл или каталог и вернуть его открытый дескриптор.

## Синтаксис

```limbo
create: fn(s: string, mode, perm: int): ref FD;
```

## Параметры

- `s` — Новый путь с доступным для записи родительским каталогом в пространстве вызывающего.
- `mode` — Для файла используйте `Sys->OWRITE`. Флаг `Sys->OEXCL` отклоняет занятое имя. Для каталога используйте `Sys->OREAD`.
- `perm` — DisVM принимает `8r666` для обычного файла и `Sys->DMDIR | 8r777` для каталога. Фактические права зависят от провайдера и umask хоста.

## Результат и ошибки

Возвращает [FD](Sys.FD.md) или `nil` с диагностикой при отказе. Обычное создание на запись может усечь существующий файл с соответствующими правами. Для нового имени используйте флаг исключительного создания. Последняя ссылка освобождает FD. Создание каталога требует поддержки провайдера.

## Доступность

Штатный интерфейс Inferno Limbo Sys. Указанные режимы и результаты относятся к DisVM в поставке DesktopIDE.

## Пример

Подключите `include "sys.m";` и загрузите `sys := load Sys Sys->PATH;` в `init()` перед этим кодом. Запустите в доступном для записи каталоге со свободным именем.

```limbo
fd := sys->create("reference-new.txt", Sys->OWRITE | Sys->OEXCL, 8r666);
if(fd != nil) {
    fd = nil;
    sys->print("created\n");
    sys->remove("reference-new.txt");
} else {
    sys->print("create: %r\n");
}
```

[Sys.open](Sys.open.md) · [Sys.remove](Sys.remove.md) · [Контракт файлов DisVM](../../../../disVM/runtime/MKDIR.md) · [Реализация](../../../../disVM/runtime/host_runtime/system_entries.inc) · [Официальный справочник](https://inferno-os.org/inferno/man/2/sys-open.html)
