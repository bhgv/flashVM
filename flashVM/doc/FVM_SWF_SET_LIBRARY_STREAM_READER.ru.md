# fvm_swf_set_library_stream_reader

[English](FVM_SWF_SET_LIBRARY_STREAM_READER.md) · [Загрузка SWF и изображений из AS3](AVM2_SWF_LOADER.ru.md)

Устанавливает провайдера для AVM2 `Loader.load`, `URLLoader.load` и
`URLStream.load`. Очередь выдаёт до одной подтверждённой порции по запросу
за такт владельца. Подключите `<flashvm/swf.h>` и библиотеку `flashvm`.

```c
FVM_Result fvm_swf_set_library_stream_reader(FVM_Context *context,
    FVM_SWFLibraryOpenStream reader, void *userdata);
```

| Параметр | Контракт |
| --- | --- |
| `context` | Контекст, который владеет плеером и выполняет вызовы. |
| `reader` | Обработчик последующих открытий. Значение `NULL` снимает его. |
| `userdata` | Заимствованный аргумент `reader`. Храните до замены обработчика или уничтожения контекста. Открытые потоки удерживают собственный `state`. |

Возвращает [`FVM_OK`](../include/flashvm/flashvm.h#L44) при установке и снятии. Возвращает [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47)
для нулевого контекста, при уничтожении, импорте, сборке мусора или внутри
защищённого нативного обработчика. Меняйте провайдера у владельца между
операциями VM. При создании контекста обработчик равен `NULL`.

## Обработчики провайдера

`reader(base, reference, out, userdata)` получает заимствованные пути с
терминатором NUL и обнулённый дескриптор. `base` содержит путь исходного
фильма или значение, установленное через [`fvm_swf_set_library_reader`](../include/flashvm/swf.h#L80).
`reference` содержит относительный или абсолютный путь VFS. При успехе
запишите в `out->location` канонический непустой путь длиной до 4 096 байтов,
а в `out->size` точный размер закодированных данных. Для URLLoader и URLStream источник
может быть пустым. Заполните
`out->read`, `out->state` и при необходимости `out->release`. Строка
`location` доступна до освобождения потока.

`read(state, offset, bytes, capacity, used)` записывает до `capacity`
байтов с позиции `offset` в буфер VM. Позиции и размеры измеряются в байтах
закодированных данных. `capacity` равна свободному остатку буфера.
Провайдер учитывает ограничения источника, в том числе действующий предел
открытого fid при чтении файла Styx. При [`FVM_OK`](../include/flashvm/flashvm.h#L44) запишите положительное число в `*used`.
Разрешена короткая порция. Ноль или число больше ёмкости завершает запрос
с ошибкой. Буфер действует до конца вызова. VM один раз вызывает
`release(state)`, если обработчик выдан, в том числе при ошибке открытия.
Обработчики выполняются у владельца VM. Синхронный запрос VFS может ждать ответа.

Асинхронный провайдер заполняет поле `poll_size`. Если длина ещё
неизвестна, обработчик открытия оставляет `out->size` равным нулю и
возвращает [`FVM_OK`](../include/flashvm/flashvm.h#L44) после принятия запроса. VM вызывает
`poll_size(state, &size)` до получения точного размера. Пустой результат
завершает загрузку без вызова `read`.
`poll_size` и `read` могут вернуть [`FVM_SWF_STREAM_PENDING`](../include/flashvm/swf.h#L84) во время
ожидания и сохраняют выходные параметры прежними. VM повторяет вызов на
следующем такте и сообщает прогресс после получения подтверждённых байтов.
Провайдер может удерживать собственное состояние операции. Буферы VM и
адреса выходных параметров заимствуются только на время вызова. При
`release(state)` провайдер отменяет и освобождает свою операцию.

Возврат [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) из обработчика открытия передаёт конкретный
запрос провайдеру полного буфера. Другие ошибки провайдера вызывают
`IO_ERROR`. VM передаёт ошибки нехватки памяти и ожидающие исключения.
Настроенный предел памяти ограничивает суммарный размер закодированных и
распакованных буферов ожидающих запросов. Loader распаковывает CWS по мере
получения порций и сообщает прогресс в закодированных байтах.
`URLStream` выдаёт только подтверждённый префикс. `URLLoader` публикует
текст, бинарные данные или разобранные переменные после завершения.
`Loader.loadBytes` использует снимок памяти. Импорт библиотек SWF
читает полный буфер. API доступен на портах FlashVM с поддержкой AVM2 Loader.

## Пример

[Провайдер в памяти](../tests/avm2_loader_stream.cpp) регистрирует
обработчик, проверяет рост позиции чтения, отменяет первый запрос из
`PROGRESS` и прерывает следующий после первой порции. Последний запрос
завершается и освобождает ресурс. [Провайдер Styx](../src/styxrpc/movie_stream.c)
удерживает один fid и опрашивает готовность в нативных мультиплексируемых сессиях.

[Открытый заголовок](../include/flashvm/swf.h) · [Регистрация](../src/swf/import_assets.cpp) · [Жизнь потока](../src/avm2/loader_stream.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:368](../src/core/runtime.hpp#L368) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_swf_set_library_reader` | function | [include/flashvm/swf.h:80](../include/flashvm/swf.h#L80) |
| `fvm_swf_set_library_stream_reader` | function | [include/flashvm/swf.h:136](../include/flashvm/swf.h#L136) |
| `FVM_SWF_STREAM_PENDING` | macro / define | [include/flashvm/swf.h:84](../include/flashvm/swf.h#L84) |
| `FVM_SWFLibraryOpenStream` | callback typedef | [include/flashvm/swf.h:126](../include/flashvm/swf.h#L126) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
