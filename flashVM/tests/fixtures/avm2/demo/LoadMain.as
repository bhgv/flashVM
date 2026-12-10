// Copyright (c) 2026 bhgv
// EN: Drive success, supersession, cancellation, failure, recovery and unload through LoaderInfo.
// RU: Проверить через LoaderInfo загрузку, замену, отмену, отказ, восстановление и выгрузку.
package demo
{
    import flash.display.DisplayObject;
    import flash.display.Loader;
    import flash.display.LoaderInfo;
    import flash.display.MovieClip;
    import flash.events.Event;
    import flash.events.IOErrorEvent;
    import flash.events.ProgressEvent;
    import flash.net.URLRequest;

    public class LoadMain extends MovieClip
    {
        private var loader:Loader;         // Loader mounted in the main movie.
        private var cancelled:Loader;      // Separate Loader used to cancel inside open.
        private var first:Boolean = true;  // Successful child schedules the invalid replacement.
        private var remembered:DisplayObject; // Keep the first content across its unload.


        // EN: Register the lifecycle handlers and issue competing requests before the first tick ends.
        // RU: Зарегистрировать обработчики и поставить конкурирующие запросы до конца первого такта.
        public function LoadMain()
        {
            loader = new Loader();
            addChild(loader);
            var info:LoaderInfo = loader.contentLoaderInfo;
            info.addEventListener(Event.OPEN, opened);
            info.addEventListener(Event.OPEN, opened);
            info.addEventListener(Event.OPEN, early, false, 5);
            info.addEventListener(ProgressEvent.PROGRESS, progress);
            info.addEventListener(Event.INIT, initialized);
            info.addEventListener(Event.COMPLETE, removedHandler);
            trace("listener", info.hasEventListener(Event.COMPLETE));
            info.removeEventListener(Event.COMPLETE, removedHandler);
            trace("removed", info.hasEventListener(Event.COMPLETE));
            info.addEventListener(Event.COMPLETE, completed);
            info.addEventListener(Event.UNLOAD, unloaded);
            info.addEventListener(IOErrorEvent.IO_ERROR, failed);

            var request:URLRequest = new URLRequest("superseded.swf");
            loader.load(request);
            request.url = "sub/child.swf";
            loader.load(request);
            request.url = "mutated.swf";

            cancelled = new Loader();
            cancelled.contentLoaderInfo.addEventListener(Event.OPEN, cancelOpen);
            cancelled.contentLoaderInfo.addEventListener(Event.COMPLETE, removedHandler);
            cancelled.load(new URLRequest("cancel-before-open.swf"));
            cancelled.close();
            cancelled.load(new URLRequest("cancel-in-open.swf"));
            trace("queued", numChildren, loader.content);
        }


        // EN: Higher-priority open listener. RU: Слушатель open с повышенным приоритетом.
        private function early(event:Event):void
        {
            trace("priority", event.type);
        }


        // EN: Observe that open sees an empty native container. RU: Проверить пустой контейнер в open.
        private function opened(event:Event):void
        {
            trace(event.type, loader.numChildren);
        }


        // EN: Read both progress byte counts. RU: Прочитать оба счётчика progress.
        private function progress(event:ProgressEvent):void
        {
            trace(event.type, event.bytesLoaded, event.bytesTotal);
        }


        // EN: Read the initialized child and its LoaderInfo. RU: Прочитать потомка и его LoaderInfo.
        private function initialized(event:Event):void
        {
            trace(event.type, loader.content.x, loader.content.loaderInfo.url, loader.numChildren);
        }


        // EN: Schedule replacement after the first success, then explicit unload after recovery.
        // RU: После первого успеха назначить замену, после восстановления запросить выгрузку.
        private function completed(event:Event):void
        {
            trace(event.type, event.target.bytesLoaded);
            if (first)
            {
                first = false;
                remembered = loader.content;
                loader.load(new URLRequest("invalid.swf"));
            }
            else
            {
                loader.unload();
            }
        }


        // EN: Verify unloaded content is detached while its retained value remains usable.
        // RU: Проверить отсоединение выгруженного объекта при сохранённой ссылке.
        private function unloaded(event:Event):void
        {
            trace(event.type, loader.content, loader.numChildren);
            if (remembered)
            {
                trace("former", remembered.x, remembered.parent);
                remembered = null;
            }
        }


        // EN: Observe the I/O error and recover with a different SWF on a later tick.
        // RU: Прочитать ошибку ввода-вывода и восстановиться другим SWF на следующем такте.
        private function failed(event:IOErrorEvent):void
        {
            trace(event.type, event.text);
            loader.load(new URLRequest("replacement.swf"));
        }


        // EN: Cancel at open before the provider may read. RU: Отменить в open до чтения провайдером.
        private function cancelOpen(event:Event):void
        {
            trace("cancel", event.type);
            cancelled.close();
        }


        // EN: A trace here indicates an incorrectly retained listener.
        // RU: Этот вывод означает, что удалённый или отменённый слушатель вызван ошибочно.
        private function removedHandler(event:Event):void
        {
            trace("unexpected", event.type);
        }
    }
}
