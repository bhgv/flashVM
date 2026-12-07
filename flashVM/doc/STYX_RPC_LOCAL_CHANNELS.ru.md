# Каналы Styx в самостоятельной FlashVM

[English](STYX_RPC_LOCAL_CHANNELS.md) · [API каналов](ACTIONSCRIPT_EXTENSIONS.ru.md#каналы) · [Пара FlashVM](STYX_RPC_PEER_CHANNELS.ru.md)

Обычный настольный плеер создаёт частные каналы UniBus без подключённой FlashVM
или DisVM. При создании первого канала или передаче живой записи потоку он
запускает существующий сервер каналов на частной паре Unix-сокетов. Фильм
и его потоки используют одну сессию. Настраивать слушатель не требуется.

В нативной сборке Linux64 с профилем [`OS_PORTS`](../cmake/BuildDefinitions.cmake#L11)
служба включена по умолчанию. CMake собирает C SDK из исходников в `lib/`.
Установленный хостовый SDK можно выбрать через `CMAKE_PREFIX_PATH`. Для
динамической библиотеки плеера внешние архивы SDK должны быть собраны с PIC.
Если в существующем каталоге сборки стоит `FVM_ENABLE_STYXRPC=OFF`,
перезапустите настройку с `-DFVM_ENABLE_STYXRPC=ON`.

```sh
cmake -HflashVM -Bbuild/flash -DFVM_BUILD_DESKTOP_FRONTEND=ON
cmake --build build/flash --target flashvm_player
```

`new Channel()` создаёт очередь без пути VFS. Передавайте скаляры, графы
и живые `ref` обычным методом `send`. Передайте `token` потоку, чтобы
он открыл свой fid через `new Channel(token)`. Держите исходный объект
открытым до подключения. Жетон самостоятельного фильма действует в его сессии.

## fvm_styxrpc_local_channels

```c
FVM_Result fvm_styxrpc_local_channels(FVM_Context *context);
```

Подключите [flashvm/styxrpc_channel.h](../include/flashvm/styxrpc_channel.h)
и библиотеку `flashvm_styxrpc`. Вызывайте из потока, владеющего VM,
после установки стандартных объектов и перед исполнением скрипта. Вызов
устанавливает конструктор `Channel` и кодек записей потоков. Для
скомпилированного `asinc` подключите пространство `Async` через
[`fvm_async_install`](../include/flashvm/async.h#L15).

Функция возвращает [`FVM_OK`](../include/flashvm/flashvm.h#L44) при успешной настройке и повторном вызове
на том же контексте, [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) при отсутствии контекста
или конфликтующей настройке хоста, [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) при нехватке
памяти или [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48), если мост собран без нативных портов Unix.
Об ошибке открытия пары сокетов сообщает первое обращение. При закрытии
фильм отменяет операции и дожидается потоков перед остановкой сервера.
Фильм владеет службой, потоки заимствуют её на время работы.

[Реализация](../src/styxrpc/local_channels.cpp) · [Локальный сервер SDK](../../lib/styxrpc/reference/named_peer_local.ru.md)

## Проверка

Запустите из корня репозитория с собранными AS2, FIR и SWL. Проверка
использует SDL dummy и работает без оконного сервера. Она проверяет смешанный
вход `thread.run`, ответ с новой ссылкой потока, общий безымянный канал
по жетону и отмену ожидающего приёма `asinc` при закрытии фильма.

```sh
python3 ide/tests/check_flash_peers.py --standalone-channels \
  --player build/flash/frontend/flashvm_player --as2 build/as2/view/as2_viewc \
  --fir build/fir --swl build/linker/swl
```

Ожидайте по строке PASS для интерпретатора и JIT. Вход и результат потока
проходят через ту же службу. Начиная с 0.2015 предел `L` одной S-записи
соответствует формату UniBus и составляет 16 МиБ.

[Проверочный фильм](../tests/styxrpc/standalone-channels.as) · [Ожидающий поток](../tests/styxrpc/standalone-channel-wait.as)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_async_install` | function | [include/flashvm/async.h:15](../include/flashvm/async.h#L15) |
| `FVM_Context` | struct | [src/core/runtime.hpp:353](../src/core/runtime.hpp#L353) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_styxrpc_local_channels` | function | [include/flashvm/styxrpc_channel.h:172](../include/flashvm/styxrpc_channel.h#L172) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
| `OS_PORTS` | DEFS switch | [cmake/BuildDefinitions.cmake:11](../cmake/BuildDefinitions.cmake#L11) |
<!-- source-links:end -->
