# Частные каналы между ActionScript и Limbo

[English](PRIVATE_CHANNEL.md) · [Протокол и C SDK](../../reference/private_channel.ru.md) · [Справка Limbo](../../../../disVM/runtime/styx-named-api/openrecord.ru.md)

С FlashVM 0.2015 и соответствующими модулями DisVM два приложения в общей
сессии Styx могут обмениваться записями через FIFO без имени в обычной VFS.
Создатель очереди передаёт жетон по уже открытому соединению. Жетон даёт
право читать и писать участнику с доступом к тому же реестру. Держите один
fid открытым, пока партнёр присоединяется.

## Подключение и обмен

В [фильме ActionScript](private-channel_pair.as) `new Channel(1)` создаёт
очередь на одно целое сообщение. Фильм передаёт `outgoing.token` по
существующему именованному каналу `/private-sync`, получает отдельный жетон
для обратного направления и открывает `new Channel(returnToken)`.

[Программа Limbo](private-channel_pair.b) загружает `Styxnamed` и
`Styxvalue`. Она открывает принятый жетон через `named->open(flashToken)`,
создаёт обратную очередь через
`named->openrecord("", 1, Styxnamed->MixedRecords)` и передаёт `outgoing.token`
фильму.

Фильм отправляет `[ref owner[0], text]` одной записью. Поле `text` содержит
1 МиБ ASCII. Limbo раскрывает `RecordMessage.Typed` и `Message.Mixed`.
В `Field.Shared` приходит живая ячейка `Cell`, в `Field.Data` — копия
строки. Вызов `cell.set(...)` меняет исходный слот массива AS. Limbo
отправляет оба поля обратно. Фильм записывает `81` через полученную ссылку.
Limbo читает это число после закрытия входного канала. Срок жизни аренды
ячейки и срок участия в канале независимы.

## Запуск двух процессов

Из корня репозитория используйте хостовую сборку DisVM с компилятором Limbo
проекта и плеер FlashVM со Styx из той же версии. В `TOOLS` укажите каталог
сборки с подкаталогами `as2`, `fir` и `linker`, в `DIS` — каталог нативной
сборки DisVM, в `PLAYER` — путь к парному плееру.

```sh
python3 lib/styxrpc/tests/flashvm/mixed_pair.py \
  --source disVM --runtime "$DIS/disvm" --limbo "$DIS/own-limbo/limbo_dis" \
  --player "$PLAYER" --as2 "$TOOLS/as2/view/as2_viewc" \
  --fir "$TOOLS/fir/fir1" --fir-opt "$TOOLS/fir/fir1_opt" \
  --swl "$TOOLS/linker/swl" --private-channel --tcp
```

Ожидаемый вывод — `PASS native private-channel RPC paired VMs` и
`PASS Dis application completed`. Добавьте `--jit` для JIT в обеих VM.
Без `--tcp` используется пара Unix-сокетов. Проверка гоняет большую запись
в обе стороны, проверяет отзыв жетона при последнем закрытии и завершение
фильма с [потоком](private-channel_wait.as), который ожидает в `recv()` в
момент отключения DisVM. [Отдельная проверка C SDK](../named_peer_private.inc)
сравнивает все байты записи с телом 8 МиБ.

Предел `L` каждой S-записи в UniBus составляет 16 МиБ. Styx может передавать её
меньшими сообщениями. При обрыве ожидающая файловая операция завершается
ошибкой. Закрывайте каждый fid и освобождайте принятые ячейки после работы.
