// Copyright (c) 2026 bhgv
// EN: Read confirmed VFS chunks while a URLStream is connected.
// RU: Читать подтверждённые порции VFS, пока URLStream подключён.
package demo
{
    import flash.display.MovieClip;
    import flash.events.Event;
    import flash.events.ProgressEvent;
    import flash.net.URLLoader;
    import flash.net.URLRequest;
    import flash.net.URLStream;
    import flash.utils.ByteArray;

    public final class URLStreamStyxMovie extends MovieClip
    {
        private var input:URLStream = new URLStream();
        private var scratch:ByteArray = new ByteArray();
        private var previous:uint;

        // EN: Start a real relative read after installing all handlers.
        // RU: Запустить реальное относительное чтение после установки обработчиков.
        public function URLStreamStyxMovie()
        {
            input.addEventListener(Event.OPEN, opened);
            input.addEventListener(ProgressEvent.PROGRESS, received);
            input.addEventListener(Event.COMPLETE, completed);
            input.load(new URLRequest("data.bin"));
            trace("queued " + input.connected + " " + input.bytesAvailable);
        }

        // EN: Observe that confirmed metadata precedes payload.
        // RU: Проверить, что подтверждённые метаданные предшествуют данным.
        private function opened(event:Event):void
        {
            trace("open " + input.connected + " " + input.bytesAvailable);
        }

        // EN: Consume exactly the new prefix and validate the provider's byte pattern.
        // RU: Прочитать ровно новый префикс и проверить образец байтов поставщика.
        private function received(event:ProgressEvent):void
        {
            var count:uint = input.bytesAvailable;
            var first:uint = input.readUnsignedByte();
            if (count > 1)
                input.readBytes(scratch, 0, count - 1);
            var last:uint = count > 1 ? scratch[count - 2] : first;
            if (first != (previous % 251) || last != ((event.bytesLoaded - 1) % 251) ||
                count != event.bytesLoaded - previous || !input.connected || input.bytesAvailable)
                throw new Error("Unconfirmed Styx data");
            previous = event.bytesLoaded;
            trace("bytes " + count + " " + previous + " " + event.bytesTotal);
        }

        // EN: Verify that the final reply retires the stream, then load a confirmed empty file.
        // RU: Проверить закрытие потока последним ответом, затем загрузить пустой файл.
        private function completed(event:Event):void
        {
            trace("completed " + input.connected + " " + input.bytesAvailable);
            var file:URLLoader = new URLLoader();
            file.addEventListener(Event.COMPLETE, empty);
            file.load(new URLRequest("empty.txt"));
        }

        // EN: The empty source is a successful counted text result.
        // RU: Пустой источник даёт успешный текстовый результат.
        private function empty(event:Event):void
        {
            var file:URLLoader = URLLoader(event.currentTarget);
            trace("empty " + (file.data === "") + " " + file.bytesLoaded + " " + file.bytesTotal);
        }
    }
}
