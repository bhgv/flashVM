# NetStream.dispose (FP11.0 / SWF 13)

[English](AVM2_NET_STREAM_DISPOSE.md) · [Урок](../examples/actionscript/swf13_net_stream_dispose/README.ru.md) · [Воспроизведение](FLV_AVC_PLAYBACK.md)

## Синтаксис и время жизни

```actionscript
public function dispose():void
```

Получатель — `flash.net.NetStream`. Без параметров и возвращаемого значения.
Останавливает воспроизведение, отменяет старый запрос данных и освобождает
декодированный кадр. В отличие от `close()`, сохраняющего последний кадр
обычного Video, `dispose()` очищает кадр всех Video, всё ещё связанных
с потоком. В данной реализации обе операции очищают нативные плоскости
StageVideo. Они не удаляют обычные объекты Video со сцены. Поток сохраняет
соединение и связи с поверхностями; допустим повторный play. Повторный
вызов безопасен.

```actionscript
var connection:NetConnection = new NetConnection();
connection.connect(null);
var stream:NetStream = new NetStream(connection);
var screen:Video = new Video(320, 240);
addChild(screen);
screen.attachNetStream(stream);
stream.play("clip.flv");
// Позже, например, в обработчике интерфейса:
stream.dispose();
stream.play("another.flv");
```

Доступность определяется SWF и профилем реально вызывающего фильма;
нужны FP11.0 и SWF13. Метод не добавляется в AVM1. Связанный Function
использует тот же допуск и число аргументов.

## Нативная интеграция с хостом

[`fvm_avm2_net_stream_dispose`](../include/flashvm/avm2_net_stream.h#L27) из открытого заголовка C89
вызывается обоими движками AVM2. Передать контекст-владелец и удерживаемый
нативный NetStream. Вызов только в потоке владельца вне GC и разрушения.
При неверных объектах возвращается ошибка; обычный путь закрытия
может доставить событие соединения. При ошибке выделения часть поверхностей
может остаться неочищенной; повтор безопасен. C ABI не зависит от
исторического профиля гостя. См. [общую реализацию](../src/standard/connection/net_stream.cpp)
и [путь вывода Video](../src/standard/connection/net_stream_video.cpp).

Тест публикует синтетический RGBA-пиксель обычным нативным путём и проверяет
реальный растр, связи, отмену ожидающей передачи, повторное использование
и плоскости хоста. Это не проверка кодека, сетевого сервера или физического
графического устройства. Сжатое медиа, RTMP-обработчики и смешанные
Loader-домены остаются отдельными проверками.

Метаданные исходного MP4 — [fvm_avm2_net_stream_set_mp4_metadata](FVM_AVM2_NET_STREAM_SET_MP4_METADATA.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm2_net_stream_dispose` | function | [include/flashvm/avm2_net_stream.h:27](../include/flashvm/avm2_net_stream.h#L27) |
| `fvm_avm2_net_stream_set_mp4_metadata` | function | [include/flashvm/avm2_net_stream.h:44](../include/flashvm/avm2_net_stream.h#L44) |
<!-- source-links:end -->
