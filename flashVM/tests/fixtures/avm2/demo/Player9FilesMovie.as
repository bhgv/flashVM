/* Copyright (c) 2026 bhgv
 * EN: Open and cancel hosted choosers and read the selected files through typed AS3.
 * RU: Открыть и отменить выбор файлов у хоста и прочитать результат из AS3.
 */
package demo
{
    import flash.display.MovieClip;
    import flash.events.Event;
    import flash.events.ProgressEvent;
    import flash.net.FileReference;
    import flash.net.FileReferenceList;
    import flash.net.URLRequest;

    public final class Player9FilesMovie extends MovieClip
    {
        private var single:FileReference;          /* Chooser accepting one file. */
        private var multiple:FileReferenceList;    /* Chooser accepting a list. */
        private var destination:FileReference;
        private var cancelled:FileReference;       /* Third chooser whose serial becomes stale. */


        /* EN: Send both supported chooser forms and cancel the third request.
         * RU: Отправить оба вида запросов выбора и отменить третий запрос. */
        public function Player9FilesMovie()
        {
            single = new FileReference();
            multiple = new FileReferenceList();
            cancelled = new FileReference();
            destination = new FileReference();
            single.addEventListener(Event.OPEN, opened);
            single.addEventListener(ProgressEvent.PROGRESS, transferred);
            single.addEventListener(Event.COMPLETE, completed);
            destination.addEventListener(Event.SELECT, opened);
            destination.addEventListener(Event.COMPLETE, completed);
            trace("browse", single.browse(), multiple.browse(), cancelled.browse());
            cancelled.cancel();
            addEventListener(Event.ENTER_FRAME, readSelection);
        }


        /* EN: Read copied metadata on the tick after the owner completes the requests.
         * RU: Прочитать скопированные метаданные на такте после завершения запросов хостом. */
        private function readSelection(event:Event):void
        {
            var files:Array = multiple.fileList;
            if (files.length === 0)
            {
                return;
            }
            removeEventListener(Event.ENTER_FRAME, readSelection);
            trace("metadata", single.name, single.type, single.size, single.creator,
                single.creationDate.time, single.modificationDate.time);
            var first:FileReference = FileReference(files[0]);
            var second:FileReference = FileReference(files[1]);
            trace("list", files.length, first !== single, first.name, first.size, second.name, second.size);
            var unselected:Boolean;
            try
            {
                destination.upload(new URLRequest("https://media.example/upload"));
            }
            catch (error:Error)
            {
                unselected = error.errorID == 2176;
            }
            trace("upload requires selection", unselected);
            single.upload(new URLRequest("https://media.example/upload"), "artwork");
            destination.download(new URLRequest("https://media.example/download"), "asset.png");
        }


        private function opened(event:Event):void
        {
            trace(event.type, event.target === single ? "upload" : "download");
        }


        private function transferred(event:ProgressEvent):void
        {
            trace("progress", event.target === single, event.bytesLoaded, event.bytesTotal);
        }


        private function completed(event:Event):void
        {
            var file:FileReference = FileReference(event.target);
            trace("complete", file === single ? "upload" : "download", file.name, file.size);
        }
    }
}
