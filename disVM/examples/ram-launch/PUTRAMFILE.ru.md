# Styxupload.putramfile

[English](PUTRAMFILE.md) · [Справочник API](API.ru.md)

```limbo
include "sys.m";
include "styxupload.m";

putramfile: fn(mount, name, path: string): int;
```

Загрузите `styxupload.dis` на отправляющей DisVM. `mount` — абсолютная
точка маунта Styx, `name` — новое имя UTF-8 в каталоге RAM получателя,
`path` — местный файл VFS. Функция открывает файл, определяет длину по
тому же дескриптору и передаёт его в [`putram`](PUTRAM.ru.md).
Каталог или недоступный источник дают результат `0`. Результат `1`
подтверждает публикацию, `-1` сообщает о неподтверждённой записи.
Вызов может ждать местный и удалённый ввод-вывод и владеет обоими
дескрипторами до возврата.

```limbo
status := upload->putramfile("/peer", "table.bin", "/input/table.bin");
```

[Реализация](../../limbo/styxupload.b) · [Настройка получателя](RAM-FILES.ru.md)
