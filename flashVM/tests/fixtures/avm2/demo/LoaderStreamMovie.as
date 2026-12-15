// Copyright (c) 2026 bhgv
// EN: Check staged Loader progress, cancellation, short reads and recovery.
// RU: Проверить поэтапный прогресс Loader, отмену, короткое чтение и восстановление.
package demo
{
    import flash.display.Loader;
    import flash.display.LoaderInfo;
    import flash.display.MovieClip;
    import flash.events.Event;
    import flash.events.IOErrorEvent;
    import flash.events.ProgressEvent;
    import flash.net.URLRequest;

    public class LoaderStreamMovie extends MovieClip
    {
        private var loader:Loader;         // One receiver reused by all requests.
        private var phase:String;          // VFS filename stem owned by the current request.
        private var cancelled:ProgressEvent; // Snapshot from the request closed by its listener.


        // EN: Attach all listeners before the first VFS request starts.
        // RU: Подключить слушателей до запуска первого запроса VFS.
        public function LoaderStreamMovie()
        {
            loader = new Loader();
            var info:LoaderInfo = loader.contentLoaderInfo;
            info.addEventListener(Event.OPEN, opened);
            info.addEventListener(ProgressEvent.PROGRESS, progress);
            info.addEventListener(IOErrorEvent.IO_ERROR, failed);
            info.addEventListener(Event.INIT, initialized);
            info.addEventListener(Event.COMPLETE, complete);
            info.addEventListener(Event.UNLOAD, unloaded);
            submit("cancel");
        }


        // EN: Admit the next case by its relative VFS path.
        // RU: Запустить следующий случай по относительному пути VFS.
        private function submit(name:String):void
        {
            phase = name;
            loader.load(new URLRequest(name + ".swf"));
        }


        // EN: Check the byte counters before the provider opens the new file.
        // RU: Проверить счётчики до открытия нового файла поставщиком.
        private function opened(event:Event):void
        {
            var info:LoaderInfo = loader.contentLoaderInfo;
            trace("open " + phase + " " + info.bytesLoaded + "/" + info.bytesTotal);
        }


        // EN: Compare each progress snapshot with LoaderInfo and close the first request.
        // RU: Сверить снимок прогресса с LoaderInfo и закрыть первый запрос.
        private function progress(event:ProgressEvent):void
        {
            var info:LoaderInfo = loader.contentLoaderInfo;
            var copy:ProgressEvent = event.clone() as ProgressEvent;
            if (info.bytesLoaded !== event.bytesLoaded || info.bytesTotal !== event.bytesTotal ||
                event.target !== info || copy.bytesTotal !== event.bytesTotal ||
                copy.bytesLoaded !== event.bytesLoaded || info.content !== null)
            {
                throw "inconsistent progress snapshot";
            }
            trace("progress " + phase + " " + event.bytesLoaded + "/" + event.bytesTotal);
            if (phase === "cancel")
            {
                cancelled = event;
                loader.close();
                trace("closed " + info.bytesLoaded + "/" + info.bytesTotal);
                submit("short");
            }
        }


        // EN: Retry after a provider reports EOF before the announced end of the stream.
        // RU: Повторить загрузку после конца потока раньше объявленной длины.
        private function failed(event:IOErrorEvent):void
        {
            var info:LoaderInfo = loader.contentLoaderInfo;
            trace("error " + phase + " " + info.bytesLoaded + "/" + info.bytesTotal);
            if (phase === "short")
            {
                submit("good");
            }
        }


        // EN: Check that the first successful frame and its header are now available.
        // RU: Проверить доступность первого успешного кадра и его заголовка.
        private function initialized(event:Event):void
        {
            var info:LoaderInfo = loader.contentLoaderInfo;
            trace("init " + (info.content !== null && info.swfVersion === 9));
        }


        // EN: The earlier progress event keeps its snapshot through completion and unload.
        // RU: Сохранённое событие прогресса удерживает снимок до завершения и выгрузки.
        private function complete(event:Event):void
        {
            var info:LoaderInfo = loader.contentLoaderInfo;
            trace("complete " + (cancelled.bytesLoaded < cancelled.bytesTotal &&
                cancelled.bytesTotal === info.bytesTotal && info.bytesLoaded === info.bytesTotal));
            loader.unload();
        }


        // EN: Close the scenario after the completed contents are detached.
        // RU: Закончить сценарий после отсоединения загруженного содержимого.
        private function unloaded(event:Event):void
        {
            trace("unload " + (loader.contentLoaderInfo.content === null));
            stop();
        }
    }
}
