# fvm_avm1_movie_load_event

[English](FVM_AVM1_MOVIE_LOAD_EVENT.md) · [Пример MovieClipLoader](AVM1_MOVIE_LOADER.ru.md) · [Регистрация очереди](FVM_AVM1_SET_MOVIE_REQUEST.ru.md)

Обновляет счётчики целевого клипа и доставляет соответствующее событие
MovieClipLoader. Подключите `flashvm/avm1_movie_loader.h` и библиотеку FlashVM.

```c
FVM_Result fvm_avm1_movie_load_event(FVM_Context *context,
                                    FVM_Object *loader, FVM_Object *target,
                                    unsigned int phase, size_t received,
                                    size_t total, const char *error,
                                    unsigned int http_status);
```

`context`, `loader` и `target` принадлежат одному живому контексту.
Для ожидающего запроса держите заимствованные объекты закреплёнными.
`received` и `total` — счётчики в байтах до
[`FVM_MOVIECLIP_CONTENT_MAX_BYTES`](../include/flashvm/movieclip.h#L56). При неизвестном размере передайте ноль.
`http_status` — статус ответа или ноль, если статус неизвестен.
SWF 8 получает его при завершении и ошибке.

| Фаза | Когда доставлять |
| --- | --- |
| [`FVM_AVM1_MOVIE_LOAD_START`](../include/flashvm/avm1_movie_loader.h#L14) | До обновлений передачи. Обычно оба счётчика начинают с нуля. |
| [`FVM_AVM1_MOVIE_LOAD_PROGRESS`](../include/flashvm/avm1_movie_loader.h#L15) | По мере изменения количества байтов. |
| [`FVM_AVM1_MOVIE_LOAD_COMPLETE`](../include/flashvm/avm1_movie_loader.h#L16) | После установки содержимого с помощью `fvm_movieclip_replace_resource()`. |
| [`FVM_AVM1_MOVIE_LOAD_ERROR`](../include/flashvm/avm1_movie_loader.h#L17) | При ошибке передачи или импорта. Передайте строку `error` с завершающим нулём, например `URLNotFound`. |

Для остальных фаз передайте нулевой указатель `error`. Вызов заимствует
строку на время работы. При завершении вызов разбирает параметры запроса
из URL установленного ресурса и назначает `onLoadInit` на первый кадр
клипа. Слушатели могут выполняться синхронно.
Доставляйте события в безопасной точке потока-владельца, освободив блокировку
транспорта, поскольку слушатель может поставить в очередь новый запрос.

[`FVM_OK`](../include/flashvm/flashvm.h#L44) означает успешное обновление и обработку события.
[`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) возвращается для неверного контекста, загрузчика,
клипа или фазы, отсутствующего текста ошибки, неверной кодировки запроса
или слишком большого счётчика.
Возможны [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) и ошибка исполнения слушателя. Хост управляет
временем жизни запроса и отбрасывает обновления отменённых запросов.

После успешного локального импорта `size` байтов передайте
[`FVM_AVM1_MOVIE_LOAD_COMPLETE`](../include/flashvm/avm1_movie_loader.h#L16). Укажите `size` в обоих счётчиках,
нулевой текст ошибки и статус ноль. Продвиньте шкалу клипа, чтобы
доставить событие инициализации.
[Объявление](../include/flashvm/avm1_movie_loader.h) · [Доставка в плеере](../frontend/common/player_impl/resource_service.inc)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AVM1_MOVIE_LOAD_COMPLETE` | macro / define | [include/flashvm/avm1_movie_loader.h:16](../include/flashvm/avm1_movie_loader.h#L16) |
| `FVM_AVM1_MOVIE_LOAD_ERROR` | macro / define | [include/flashvm/avm1_movie_loader.h:17](../include/flashvm/avm1_movie_loader.h#L17) |
| `fvm_avm1_movie_load_event` | function | [include/flashvm/avm1_movie_loader.h:56](../include/flashvm/avm1_movie_loader.h#L56) |
| `FVM_AVM1_MOVIE_LOAD_PROGRESS` | macro / define | [include/flashvm/avm1_movie_loader.h:15](../include/flashvm/avm1_movie_loader.h#L15) |
| `FVM_AVM1_MOVIE_LOAD_START` | macro / define | [include/flashvm/avm1_movie_loader.h:14](../include/flashvm/avm1_movie_loader.h#L14) |
| `FVM_Context` | struct | [src/core/runtime.hpp:352](../src/core/runtime.hpp#L352) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_MOVIECLIP_CONTENT_MAX_BYTES` | macro / define | [include/flashvm/movieclip.h:56](../include/flashvm/movieclip.h#L56) |
| `fvm_movieclip_replace_resource` | function | [include/flashvm/movieclip.h:270](../include/flashvm/movieclip.h#L270) |
| `FVM_Object` | struct | [src/core/runtime.hpp:217](../src/core/runtime.hpp#L217) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
