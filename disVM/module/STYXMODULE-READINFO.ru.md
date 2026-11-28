# Styxmodule.readinfo

[English](STYXMODULE-READINFO.md) · [Объявление](styxmodule.m#L16) · [Реализация](../limbo/styxmodule.b#L118) · [Обзор](../COMPILED-INTERFACES.ru.md)

## Синтаксис и параметры

```limbo
readinfo: fn(directory: string): array of byte;
```

Передайте инициализированному загрузчику непустой путь к смонтированному каталогу модуля. Функция открывает `.module-info`, узнаёт размер у открытого fid и считывает столько байт. Удерживайте публикацию или живой запрос до завершения.

## Результат и время жизни

Возвращает локальный массив байтов или nil, если файл описания не удаётся открыть. Ошибка входа, размер вне диапазона 1–262144 байт, режим с записью или выполнением либо несовпадение размера вызывают исключение. Операция может ждать Styx. Временный файл освобождается при выходе. Для проверки и чтения копии используйте `Vfsnative.moduledeclaration` или `Vfsnative.modulesymbol`.

## Пример

```limbo
info := loader->readinfo("/peer/mounted/catalogue.dis");
```

[См. также](VFSNATIVE-MODULEDECLARATION.ru.md) · [Запускаемый пример](../../lib/styxrpc/examples/disvm/embedded-interface/README.ru.md)
