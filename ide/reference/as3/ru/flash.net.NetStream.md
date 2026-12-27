# flash.net.NetStream

[English](../en/flash.net.NetStream.md)

Поток, созданный на `NetConnection`, хранит состояние воспроизведения и
запрашивает медиа через существующий транспорт владельца.
`Video.attachNetStream` связывает декодированный кадр со сценой.
`connect(null)` открывает локальное соединение; владелец разрешает и
предоставляет источник.

## Воспроизведение

- [play](flash.net.NetStream.play.md) запрашивает медиа и заменяет прежний источник.
- [seek](flash.net.NetStream.seek.md) ставит позицию в секундах в очередь.
- `bufferTime` задаёт требуемую буферизацию, `bufferLength` — доступный интервал.
- `time` — подтверждённая позиция в секундах, `decodedFrames` — число декодированных кадров.
- `videoCodec` сообщает кодек FLV; 7 означает AVC/H.264 в сборке MEDIA.

События передаются при общем опросе владельца. Для прогрессивного AVC
сжатые пакеты принимаются по DTS, декодированные кадры показываются по PTS,
задержанные кадры выдаются до `NetStream.Play.Stop`. Неподдерживаемый
кодек или дефектный источник вызывает `NetStream.Play.Failed`.

[Контракт NetStream](../../../../flashVM/doc/AVM1_NET_STREAM.ru.md) · [Время и доступность H.264](../../../../flashVM/doc/FLV_AVC_PLAYBACK.ru.md) · [Исполняемый пример AS3](../../../../flashVM/examples/actionscript/swf10_avc_playback/README.ru.md)
