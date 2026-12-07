# shared_mutex.as

Передаёт рабочему потоку локальный mutex и жетон канала Styx. Поток открывает собственный fid, захватывает mutex, отправляет сообщение и снимает своё участие в канале. `join()` возвращает дескриптор исходного mutex.

## Запуск и особенности

Исходник [shared_mutex.as](shared_mutex.as) показывает API для компилятора AS1/AS2 с поддержкой сценария верхнего уровня. Плееру нужна [служба каналов Styx](../../doc/STYX_RPC_LOCAL_CHANNELS.ru.md). Нативный [тест рабочего потока и мьютекса](../../tests/actionscript_mutex.cpp) проверяет передачу исходного дескриптора.

## Демонстрируемый ActionScript API

- `mutex.new` — [MUTEX_CHECKPOINT.md](../../doc/MUTEX_CHECKPOINT.md).
- `set` — [MUTEX_CHECKPOINT.md](../../doc/MUTEX_CHECKPOINT.md).
- `reset` — [MUTEX_CHECKPOINT.md](../../doc/MUTEX_CHECKPOINT.md).
- `thread.run` — [MUTEX_CHECKPOINT.md](../../doc/MUTEX_CHECKPOINT.md).
- `join` — [MUTEX_CHECKPOINT.md](../../doc/MUTEX_CHECKPOINT.md).
- `new Channel` и `token` — [каналы UniBus](../../doc/ACTIONSCRIPT_EXTENSIONS.ru.md#каналы).

[Описание в общем каталоге](../README.md#example-actionscript-shared_mutex-as).
