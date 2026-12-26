// Copyright (c) 2026 bhgv
// EN: Read a user-approved local file into a managed ByteArray using host events.
// RU: Прочитать выбранный пользователем локальный файл в ByteArray через события хоста.
package
{
    import flash.display.MovieClip;
    import flash.events.Event;
    import flash.events.ProgressEvent;
    import flash.net.FileReference;
    import flash.utils.ByteArray;


    // EN: A document with one chooser, one asynchronous load and a cancelled retry.
    // RU: Документ с одним выбором файла, асинхронной загрузкой и отменённым повтором.
    public final class FileReferenceLoadTutorial extends MovieClip
    {
        private var file:FileReference; // [GC:] EN/RU: Selected file / Выбранный файл.
        private var complete:Boolean = false; // EN/RU: Enables the next-frame check / Разрешает проверку на следующем кадре.


        // EN: Install listeners before browsing; no filesystem path is supplied by the script.
        // RU: Установить слушателей до browse; скрипт не передаёт путь файловой системы.
        public function FileReferenceLoadTutorial()
        {
            super();
            file = new FileReference();
            trace("members", "load" in file, "data" in file, file.hasOwnProperty("load"), file.hasOwnProperty("data"));
            try
            {
                trace(file.data);
            }
            catch (error:Error)
            {
                trace("before data", error.errorID);
            }
            try
            {
                file.load();
            }
            catch (error:Error)
            {
                trace("before load", error.errorID);
            }
            file.addEventListener(Event.SELECT, selected);
            file.addEventListener(Event.OPEN, opened);
            file.addEventListener(ProgressEvent.PROGRESS, progress);
            file.addEventListener(Event.COMPLETE, loaded);
            addEventListener(Event.EXIT_FRAME, verifyAfterGC);
            trace("browse", file.browse());
        }


        // EN: The host has granted an opaque selection. Request bytes, not a path.
        // RU: Хост разрешил непрозрачный выбор файла. Запросить байты, а не путь.
        private function selected(event:Event):void
        {
            trace("selected", file.name, file.size);
            try
            {
                file.load();
            }
            catch (error:Error)
            {
                trace("unavailable", error.errorID);
                return;
            }
            trace("started");
            try
            {
                trace(file.data);
            }
            catch (error:Error)
            {
                trace("pending data", error.errorID);
            }
            try
            {
                file.load();
            }
            catch (error:Error)
            {
                trace("busy", error.errorID);
            }
        }


        // EN: Event delivery occurs after the host callback has returned.
        // RU: Событие приходит после возврата из обработчика запроса хоста.
        private function opened(event:Event):void
        {
            trace("open", event.target === file);
        }


        // EN: Both counts describe the selected file, in bytes.
        // RU: Оба числа описывают выбранный файл в байтах.
        private function progress(event:ProgressEvent):void
        {
            trace("progress", event.bytesLoaded, event.bytesTotal);
        }


        // EN: Successful completion exposes the bytes before dispatching COMPLETE.
        // RU: При успехе байты доступны ещё до доставки события COMPLETE.
        private function loaded(event:Event):void
        {
            var bytes:ByteArray = file.data;
            trace("complete", event.target === file, bytes.length, bytes.position,
                bytes.readUnsignedByte(), bytes.readUnsignedByte(),
                bytes.readUnsignedByte(), bytes.readUnsignedByte());
            bytes.position = 0;
            try
            {
                Object(file)["data"] = new ByteArray();
            }
            catch (error:Error)
            {
                trace("readonly", error.errorID);
            }
            trace("identity", file.data === bytes);
            complete = true;
        }


        // EN: Read the retained buffer after host GC, then cancel a fresh request.
        // RU: Прочитать удержанный буфер после GC хоста и отменить новый запрос.
        private function verifyAfterGC(event:Event):void
        {
            if (!complete)
            {
                return;
            }
            complete = false;
            removeEventListener(Event.EXIT_FRAME, verifyAfterGC);
            var prior:ByteArray = file.data;
            trace("retained", prior.length, prior.readUnsignedByte());
            file.load();
            file.cancel();
            try
            {
                trace(file.data);
            }
            catch (error:Error)
            {
                trace("cancelled data", error.errorID);
            }
            trace("prior", prior.length, prior.position);
            file.removeEventListener(Event.SELECT, selected);
            file.removeEventListener(Event.OPEN, opened);
            file.removeEventListener(ProgressEvent.PROGRESS, progress);
            file.removeEventListener(Event.COMPLETE, loaded);
        }
    }
}
