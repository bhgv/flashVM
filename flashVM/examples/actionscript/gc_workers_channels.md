# gc_workers_channels.as

Связывает именованную worker-функцию, отложенный запуск, передачу сообщения по общему каналу и join. После завершения убирает ссылку на worker и вызывает GC; демонстрирует координацию ресурсов между изолированными VM.

## Запуск и особенности

Исходник: [gc_workers_channels.as](gc_workers_channels.as). Требуется плеер со службой Styx и компилятор AS1/AS2 → SWF/AVM1. Владелец передаёт потоку жетон вместе со значением `42`, затем получает `42` из канала и как результат `join()`.
Этот пример использует сценарий верхнего уровня. Проверка [обычного плеера](../../doc/STYX_RPC_LOCAL_CHANNELS.ru.md#проверка) собирает отдельные обработчики штатным компилятором проекта и проверяет тот же обмен с работающим потоком.

## Демонстрируемый ActionScript API

- `thread.runSuspended` — [ACTIONSCRIPT_EXTENSIONS.md](../../doc/ACTIONSCRIPT_EXTENSIONS.md).
- `start` — [ACTIONSCRIPT_EXTENSIONS.md](../../doc/ACTIONSCRIPT_EXTENSIONS.md).
- `join` — [ACTIONSCRIPT_EXTENSIONS.md](../../doc/ACTIONSCRIPT_EXTENSIONS.md).
- `new Channel` — [ACTIONSCRIPT_EXTENSIONS.md](../../doc/ACTIONSCRIPT_EXTENSIONS.md).
- `send` — [ACTIONSCRIPT_EXTENSIONS.md](../../doc/ACTIONSCRIPT_EXTENSIONS.md).
- `recv` — [ACTIONSCRIPT_EXTENSIONS.md](../../doc/ACTIONSCRIPT_EXTENSIONS.md).
- `gc.collect` — [ACTIONSCRIPT_EXTENSIONS.md](../../doc/ACTIONSCRIPT_EXTENSIONS.md).

[Описание в общем каталоге](../README.md#example-actionscript-gc_workers_channels-as).
