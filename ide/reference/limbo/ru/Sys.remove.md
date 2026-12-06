# Sys.remove

[English](../en/Sys.remove.md)

Удалить обычный файл, нативную символическую ссылку или пустой каталог из пространства вызывающего.

## Синтаксис

```limbo
remove: fn(s: string): int;
```

## Параметры

- `s` — Путь записи для удаления. Используйте допустимый непустой путь у провайдера с поддержкой удаления.

## Результат и ошибки

Возвращает `0` при успехе или `-1` с диагностикой при отказе. Операция один раз выбирает родителя и имя и применяет удаление к этому выбору. Непустые каталоги и защищённые корни отклоняются. Отменённая операция могла уже применить изменение. Нативные дескрипторы Unix могут оставаться доступными после unlink.

## Доступность

Штатный интерфейс Inferno Limbo Sys. Указанные режимы и результаты относятся к DisVM в поставке DesktopIDE.

## Пример

Подключите `include "sys.m";` и загрузите `sys := load Sys Sys->PATH;` в `init()` перед этим кодом. Используйте записываемый каталог со свободным именем. Пример удаляет созданный им файл и выводит `remove 0`.

```limbo
fd := sys->create("reference-delete.txt", Sys->OWRITE | Sys->OEXCL, 8r666);
if(fd != nil) {
    fd = nil;
    result := sys->remove("reference-delete.txt");
    sys->print("remove %d\n", result);
}
```

[Sys.create](Sys.create.md) · [Sys.wstat](Sys.wstat.md) · [Контракт DisVM](../../../../disVM/runtime/NAMESPACE-REMOVE.md) · [Реализация](../../../../disVM/runtime/vfs/remove.c) · [Официальный справочник](https://inferno-os.org/inferno/man/2/sys-remove.html)
