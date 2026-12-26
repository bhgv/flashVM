// Copyright (c) 2026 bhgv
// EN: Exercise binary, text and XML snapshots through the owner file host.
// RU: Проверить бинарные, текстовые и XML-снимки через файловый хост владельца.
package
{
    import flash.display.MovieClip;
    import flash.events.Event;
    import flash.events.ProgressEvent;
    import flash.net.FileReference;
    import flash.utils.ByteArray;

    public final class FileReferenceSaveTutorial extends MovieClip
    {
        private var file:FileReference = new FileReference(); // One reused receiver. / Повторный получатель.
        private var block:ByteArray = new ByteArray(); // Original bytes, then mutated. / Исходные байты, затем правка.
        private var step:int = 0; // Completion count. / Число завершений.


        // EN: Start a binary save and check operation-order and basename failures.
        // RU: Начать бинарную запись и проверить ошибки имени и порядка операций.
        public function FileReferenceSaveTutorial()
        {
            super();
            trace("save member", "save" in file, file.hasOwnProperty("save"));
            file.addEventListener(Event.SELECT, selected);
            file.addEventListener(Event.OPEN, opened);
            file.addEventListener(ProgressEvent.PROGRESS, progress);
            file.addEventListener(Event.COMPLETE, completed);
            block.writeByte(65);
            block.writeByte(0);
            block.writeByte(66);
            block.writeByte(255);
            block.position = 2;
            try
            {
                file.save(block, "binary.bin");
            }
            catch (error:Error)
            {
                trace("no host", error.errorID);
                return;
            }
            trace("cursor", block.position);
            block[0] = 90;
            block.length = 1;
            try
            {
                file.save("busy");
            }
            catch (error:Error)
            {
                trace("busy", error.errorID);
            }
        }


        // EN: Report only host-approved basename and file length from the event.
        // RU: Показать только разрешённое имя без пути и размер из события.
        private function selected(event:Event):void
        {
            trace("selected", file.name, file.size);
        }


        // EN: Report that native output has opened after selection.
        // RU: Показать открытие нативной записи после выбора.
        private function opened(event:Event):void
        {
            trace("opened");
        }


        // EN: Observe monotonically increasing bytes for the active snapshot.
        // RU: Наблюдать монотонный счётчик байтов активного снимка.
        private function progress(event:ProgressEvent):void
        {
            trace("progress", event.bytesLoaded, event.bytesTotal);
        }


        // EN: Chain requests only after completion; cancel the last empty one.
        // RU: Начинать следующий запрос после завершения; отменить последний пустой.
        private function completed(event:Event):void
        {
            trace("complete", ++step);
            if (step == 1)
            {
                try
                {
                    file.save("bad", "../bad");
                }
                catch (error:Error)
                {
                    trace("basename", error.errorID);
                }
                file.save("A\u0000Б", "text.txt");
            }
            else if (step == 2)
            {
                file.save(<x>я</x>, "tree.xml");
            }
            else
            {
                file.save("", "empty.bin");
                file.cancel();
                trace("cancelled");
            }
        }
    }
}
