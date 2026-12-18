// Copyright (c) 2026 bhgv
// EN: Check staged Loader progress, cancellation, short reads and recovery.
// RU: Проверить поэтапный прогресс Loader, отмену, короткое чтение и восстановление.
package demo
{
    import flash.display.DisplayObjectContainer;
    import flash.display.Loader;
    import flash.display.LoaderInfo;
    import flash.display.MovieClip;
    import flash.display.Sprite;
    import flash.events.Event;
    import flash.events.IOErrorEvent;
    import flash.events.ProgressEvent;
    import flash.net.URLRequest;
    import flash.utils.ByteArray;

    [SWF(width="366", height="210", frameRate="18")]
    public class LoaderStreamMovie extends MovieClip
    {
        private var loader:Loader;         // One receiver reused by all requests.
        private var phase:String;          // VFS filename stem owned by the current request.
        private var cancelled:ProgressEvent; // Snapshot from the request closed by its listener.


        // EN: Attach all listeners before the first VFS request starts.
        // RU: Подключить слушателей до запуска первого запроса VFS.
        public function LoaderStreamMovie()
        {
            var main:LoaderInfo = loaderInfo;
            trace("root", main.content === this && main.loader === null && main === loaderInfo,
                main.url, main.loaderURL, main.width, main.height, main.frameRate,
                main.swfVersion, main.actionScriptVersion, main.contentType,
                main.bytesLoaded + "/" + main.bytesTotal);
            var source:ByteArray = main.bytes;
            trace("root bytes", source.position, source.readUTFBytes(3), main.bytes.position);
            var child:Sprite = new Sprite();
            var detached:Boolean = child.loaderInfo === null;
            addChild(child);
            var attached:Boolean = child.loaderInfo === main;
            removeChild(child);
            trace("root life", detached, attached, child.loaderInfo === null);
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
            if (info.bytes !== null)
            {
                throw "stale source before initialization";
            }
            trace("open " + phase + " " + info.bytesLoaded + "/" + info.bytesTotal + " " + info.loaderURL);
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
            var attached:Boolean;
            try
            {
                var content:DisplayObjectContainer = info.content as DisplayObjectContainer;
                var child:Sprite = new Sprite();
                content.addChild(child);
                attached = child.loaderInfo === info && content.loaderInfo === info;
            }
            catch (blocked:SecurityError)
            {
                trace("content denied", blocked.errorID);
            }
            try
            {
                var bytes:ByteArray = info.bytes;
                var signature:String = bytes.readUTFBytes(3);
                bytes[0] = 0;
                var copy:ByteArray = info.bytes;
                trace("child bytes", signature, copy.position, copy.length === info.bytesLoaded,
                      copy.readUTFBytes(3) === signature);
            }
            catch (denied:SecurityError)
            {
                trace("denied", denied.errorID);
            }
            trace("init", info.swfVersion === 9, attached,
                info.loaderURL === loaderInfo.url, info.url === "/stream/good.swf");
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
            trace("unload " + (loader.contentLoaderInfo.content === null && loader.contentLoaderInfo.bytes === null));
            stop();
        }
    }
}
