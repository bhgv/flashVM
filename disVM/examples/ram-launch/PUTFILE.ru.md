# Styxupload.putfile

[English](PUTFILE.md) · [API](API.ru.md)

Объявление `putfile: fn(mount, name, path: string): int` находится в `styxupload.m`. Функция открывает исходный файл VFS по пути `path`, берёт длину открытого объекта и закрывает его после [`put`](PUT.ru.md). Путь может быть абсолютным или относительным к рабочему каталогу. Нужен файл положительной длины, доступный для чтения до конца. Функция возвращает коды `put`, а при локальной ошибке открытия или stat возвращает `0`.

```limbo
upload := load Styxupload Styxupload->PATH;
status := upload->putfile("/peer", "job.dis", "./job.dis");
```

[Рабочий пример Limbo](caller.b) · [Реализация](../../limbo/styxupload.b)
