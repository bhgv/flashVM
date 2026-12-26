// Copyright (c) 2026 bhgv
// EN: Open a real GTK-selected file after a click and validate the native byte lifecycle.
// RU: Открыть выбранный через GTK файл после щелчка и проверить жизненный цикл байтов.
package
{
    import flash.display.MovieClip;
    import flash.events.Event;
    import flash.events.IOErrorEvent;
    import flash.events.MouseEvent;
    import flash.events.ProgressEvent;
    import flash.events.SecurityErrorEvent;
    import flash.net.FileReference;
    import flash.utils.ByteArray;


    // EN: Green means a checked load and cancelled retry; amber means chooser cancel.
    // RU: Зелёный означает проверенную загрузку и отмену повтора; янтарный — отмену выбора.
    public final class NativeFileLoadTutorial extends MovieClip
    {
        private var panel:MovieClip = new MovieClip(); // EN/RU: Input and result panel / Панель ввода и результата.
        private var file:FileReference = new FileReference(); // [GC:] EN/RU: Selected file / Выбранный файл.
        private var openedCount:int = 0; // EN/RU: OPEN events / События OPEN.
        private var loadedCount:int = 0; // EN/RU: COMPLETE events / События COMPLETE.
        private var received:Number = 0; // EN/RU: Last reported bytes / Последний размер.
        private var retrySettled:int = 0; // EN/RU: Frames since cancellation / Кадры после отмены.
        private var retryCancelled:Boolean = false; // EN/RU: Cancelled in second OPEN / Отменён во втором OPEN.
        private var failed:Boolean = false; // EN/RU: Sticky failure / Необратимый отказ.


        // EN: Install listeners before admitting the first real mouse gesture.
        // RU: Установить слушателей до первого настоящего щелчка.
        public function NativeFileLoadTutorial()
        {
            super();
            addChild(panel);
            paint(0x24486A);
            panel.addEventListener(MouseEvent.MOUSE_DOWN, clicked);
            file.addEventListener(Event.SELECT, selected);
            file.addEventListener(Event.OPEN, opened);
            file.addEventListener(ProgressEvent.PROGRESS, progress);
            file.addEventListener(Event.COMPLETE, loaded);
            file.addEventListener(Event.CANCEL, chooserCancelled);
            file.addEventListener(IOErrorEvent.IO_ERROR, denied);
            file.addEventListener(SecurityErrorEvent.SECURITY_ERROR, denied);
            addEventListener(Event.EXIT_FRAME, settleRetry);
        }


        // EN: Render an unambiguous status color to an opaque, interactive 32px square.
        // RU: Изобразить однозначный цвет результата непрозрачным квадратом 32 пикселя.
        private function paint(color:uint):void
        {
            panel.graphics.clear();
            panel.graphics.beginFill(color);
            panel.graphics.drawRect(0, 0, 32, 32);
            panel.graphics.endFill();
        }


        // EN: Refuse implicit access; the native mouse event grants just this chooser.
        // RU: Не запрашивать неявный доступ; нативное событие разрешает один выбор.
        private function clicked(event:MouseEvent):void
        {
            panel.removeEventListener(MouseEvent.MOUSE_DOWN, clicked);
            if (!file.browse())
            {
                fail();
            }
        }


        // EN: Reuse the fresh opaque selection, never a pathname supplied by script.
        // RU: Использовать непрозрачный выбор файла, а не путь из сценария.
        private function selected(event:Event):void
        {
            if (event.target !== file || (file.size != 0 && file.size != 4))
            {
                fail();
                return;
            }
            try
            {
                file.load();
            }
            catch (error:Error)
            {
                fail();
            }
        }


        // EN: Cancel the second accepted request from OPEN before the worker publishes.
        // RU: Отменить второй принятый запрос из OPEN до публикации рабочего потока.
        private function opened(event:Event):void
        {
            ++openedCount;
            if (event.target !== file || openedCount > 2)
            {
                fail();
            }
            if (openedCount == 2)
            {
                file.cancel();
                retryCancelled = true;
            }
        }


        // EN: Check exact selected totals, monotonic byte progress and no stale retry.
        // RU: Проверить точный выбранный размер, монотонность и отсутствие старого повтора.
        private function progress(event:ProgressEvent):void
        {
            if (openedCount != 1 || event.bytesTotal != file.size ||
                event.bytesLoaded < received || event.bytesLoaded > file.size)
            {
                fail();
            }
            received = event.bytesLoaded;
        }


        // EN: Verify binary bytes, start another load from COMPLETE and keep the old buffer.
        // RU: Проверить бинарные байты, начать новый запрос из COMPLETE и удержать старый буфер.
        private function loaded(event:Event):void
        {
            ++loadedCount;
            var bytes:ByteArray = file.data;
            if (loadedCount != 1 || openedCount != 1 || event.target !== file ||
                bytes.length != file.size || bytes.position != 0 || received != file.size)
            {
                fail();
                return;
            }
            if (bytes.length == 4 && (bytes.readUnsignedByte() != 65 || bytes.readUnsignedByte() != 0 ||
                bytes.readUnsignedByte() != 66 || bytes.readUnsignedByte() != 255))
            {
                fail();
                return;
            }
            file.load();
            if (bytes.length != file.size)
            {
                fail();
            }
        }


        // EN: Reject late completion after cancellation; show green only after several frames.
        // RU: Отклонить позднее завершение после отмены; показать зелёный через несколько кадров.
        private function settleRetry(event:Event):void
        {
            if (!failed && retryCancelled)
            {
                if (++retrySettled == 4)
                {
                    if (loadedCount == 1 && openedCount == 2)
                    {
                        paint(0x18C46D);
                    }
                    else
                    {
                        fail();
                    }
                }
            }
        }


        // EN: An abandoned chooser does not load a byte. RU: Отмена выбора не читает байты.
        private function chooserCancelled(event:Event):void
        {
            if (openedCount == 0 && !failed)
            {
                paint(0xE2A846);
            }
            else
            {
                fail();
            }
        }


        // EN: Convert any native error event to a visible sticky failure.
        // RU: Преобразовать любое сообщение об ошибке хоста в видимый отказ.
        private function denied(event:Event):void
        {
            fail();
        }


        // EN: Latch failure for the remaining lifetime of this test document.
        // RU: Зафиксировать отказ до конца жизни тестового документа.
        private function fail():void
        {
            failed = true;
            paint(0xC9143B);
        }
    }
}
