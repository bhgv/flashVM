# channel.create

[English](../en/channel.create.md)

Открыть очередь в памяти, файл с сериализованными записями или очередь ссылок внутри одного контекста.

## Синтаксис

```actionscript
channel.create([capacity:Number = 0]):Channel
channel.create("file", path:String[, mode:String = "rw"]):Channel
channel.create("ref", capacity:Number):Channel
```

## Параметры

- `capacity` — Максимум сообщений в очереди памяти. Целый ноль или пропуск означают очередь без ограничения размера. Для `"ref"` требуется целое от `1` до `65536`.
- `path` — Непустой путь без NUL. Его разрешает файловая система контекста.
- `mode` — Для файла `"r"` читает существующий поток записей, `"w"` создаёт или обнуляет поток для записи, `"rw"` читает и дописывает в конец. Смонтированный провайдер может ограничивать режимы.

## Результат и ошибки

Возвращает новый объект канала. Открытие файла может ждать и завершаться ошибкой провайдера или прав доступа. Очереди ссылок по умолчанию проверяют готовность и могут передавать ссылки [channel.ref](channel.ref.md) без копирования ячеек. Каналы в памяти поддерживают ожидание и [NOWAIT](channel.NOWAIT.md).

## Доступность

Расширение FlashVM для AS1/AS2. DisVM необязательна. При встраивании в C пространства имён потоков и каналов подключает `fvm_extensions_install`.

## Пример

Один слот принимает `42`. Чтение освобождает его перед закрытием.

```actionscript
var port = channel.create(1);
port.send(42, channel.NOWAIT);
trace(port.recv(channel.NOWAIT));
port.close();
```

[Файловые записи](../../../flashVM/doc/FILE_CHANNELS.ru.md) · [Очереди ссылок](../../../flashVM/doc/AS_VARIABLE_REFS.ru.md) · [Руководство по реализации](../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.ru.md) · [Реализация](../../../flashVM/src/capi/extensions_c.cpp)
