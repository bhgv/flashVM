// Copyright (c) 2026 bhgv
// EN: Play an original AVC FLV through the normal owner-supplied NetStream transport.
// RU: Воспроизвести оригинальный AVC FLV через обычный транспорт NetStream.
package // EN: Public document class. RU: Открытый класс документа.
{
    import flash.display.MovieClip; // EN: Root timeline. RU: Корневая шкала.
    import flash.events.NetStatusEvent; // EN: Native asynchronous status. RU: Асинхронный статус.
    import flash.media.Video; // EN: Display surface. RU: Поверхность показа.
    import flash.net.NetConnection; // EN: Connection to a local source. RU: Локальное соединение.
    import flash.net.NetStream; // EN: Progressive media owner. RU: Владелец прогрессивного медиа.

    public final class AVCPlaybackMovie extends MovieClip // EN: One persistent document. RU: Один документ.
    {
        private var connection:NetConnection; // EN: Retain the source connection. RU: Хранить соединение.
        private var stream:NetStream; // EN: Retain the asynchronous playback. RU: Хранить поток.
        private var screen:Video; // EN: Retain the display target. RU: Хранить цель показа.

        // EN: Set up a local request and leave all timing to the VM's owner thread.
        // RU: Настроить локальный запрос, оставив время потоку-владельцу VM.
        public function AVCPlaybackMovie()
        {
            super(); // EN: Initialize MovieClip. RU: Инициализировать MovieClip.
            stop(); // EN: Keep the document alive without repeating setup. RU: Не повторять настройку.
            connection = new NetConnection(); // EN: Create the local transport connection. RU: Соединение.
            connection.connect(null); // EN: No remote RTMP server is required. RU: Без сервера RTMP.
            stream = new NetStream(connection); // EN: Create the file playback state. RU: Состояние потока.
            stream.bufferTime = 0.1; // EN: Start with 100 ms of buffered data. RU: Буфер 100 мс.
            screen = new Video(32, 32); // EN: Display the fixture at its authored extent. RU: Размер кадра.
            addChild(screen); // EN: Add to the display list. RU: Добавить на сцену.
            screen.attachNetStream(stream); // EN: Attach the shared native decoder. RU: Связать декодер.
            stream.addEventListener(NetStatusEvent.NET_STATUS, report); // EN: Observe owner callbacks. RU: Статусы.
            stream.play("clip.flv"); // EN: Ask the host for progressive bytes. RU: Запросить порции.
            trace("request"); // EN: The request is accepted before receiving any bytes. RU: Запрос принят.
        } // EN: Construction complete. RU: Настройка завершена.

        // EN: Report only the start, natural end or failure (not sampled buffer notices).
        // RU: Сообщить о старте, естественном EOF или сбое (без опросных сообщений буфера).
        private function report(event:NetStatusEvent):void
        {
            if (event.info.code == "NetStream.Play.Start") // EN: First playable packet. RU: Первый пакет.
            {
                trace("start", stream.videoCodec); // EN: FLV codec 7 for AVC. RU: Кодек FLV 7.
            } // EN: Start branch complete. RU: Старт завершён.
            else if (event.info.code == "NetStream.Play.Stop") // EN: EOF after presentation. RU: Конец.
            {
                trace("stop", stream.decodedFrames, screen.videoWidth, screen.videoHeight); // EN: Real counts. RU: Счётчики.
            } // EN: End branch complete. RU: EOF завершён.
            else if (event.info.code == "NetStream.Play.Failed") // EN: Report unsupported/invalid media. RU: Ошибка.
            {
                trace("failed"); // EN: Do not silently pretend playback succeeded. RU: Явно сообщить отказ.
            } // EN: Failure branch complete. RU: Ошибка завершена.
        } // EN: Return to playback. RU: Вернуться в поток.
    } // EN: End document. RU: Конец документа.
} // EN: End package. RU: Конец пакета.
