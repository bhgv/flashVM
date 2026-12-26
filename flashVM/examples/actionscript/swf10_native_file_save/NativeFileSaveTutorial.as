// Copyright (c) 2026 bhgv
// EN: Save a binary snapshot using the real file window.
// RU: Сохранить бинарный снимок через настоящее файловое окно.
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


    // EN: Render green for a checked write, amber for cancellation, red for an error.
    // RU: Зелёный для проверенной записи, янтарный для отмены, красный для ошибки.
    public final class NativeFileSaveTutorial extends MovieClip
    {
        private var panel:MovieClip = new MovieClip(); // Display and input / Панель.
        private var file:FileReference = new FileReference(); // Native receiver / Получатель.
        private var selectedCount:int = 0; // SELECT count / Число SELECT.
        private var openedCount:int = 0; // OPEN count / Число OPEN.
        private var completedCount:int = 0; // COMPLETE count / Число COMPLETE.
        private var received:Number = 0; // Last progress / Последний прогресс.
        private var size:int = 4; // Exact snapshot size / Размер снимка.
        private var cancelOnOpen:Boolean = false; // Cancel after approval / Отмена после выбора.
        private var settled:int = 0; // Frames after explicit cancel / Кадры после отмены.
        private var failed:Boolean = false; // Sticky failure / Необратимая ошибка.


        // EN: Install event listeners before initiating a save.
        // RU: Установить слушатели до запуска записи.
        public function NativeFileSaveTutorial()
        {
            super();
            addChild(panel);
            paint(0x24486A);
            panel.addEventListener(MouseEvent.MOUSE_DOWN, clicked);
            file.addEventListener(Event.SELECT, selected);
            file.addEventListener(Event.OPEN, opened);
            file.addEventListener(ProgressEvent.PROGRESS, progress);
            file.addEventListener(Event.COMPLETE, complete);
            file.addEventListener(Event.CANCEL, dismissed);
            file.addEventListener(IOErrorEvent.IO_ERROR, denied);
            file.addEventListener(SecurityErrorEvent.SECURITY_ERROR, denied);
            addEventListener(Event.EXIT_FRAME, settle);
        }


        // EN: Render an opaque 32x32 state panel; input uses the same geometry.
        // RU: Отобразить непрозрачную панель 32x32; ввод использует ту же геометрию.
        private function paint(color:uint):void
        {
            panel.graphics.clear();
            panel.graphics.beginFill(color);
            panel.graphics.drawRect(0, 0, 32, 32);
            panel.graphics.endFill();
        }


        // EN: Left/top saves binary; bottom saves empty; right cancels after OPEN.
        // The guest suggests only a basename. It cannot choose a directory.
        // RU: Слева вверху запись бинарного, внизу пустого; справа отмена после OPEN.
        // Сценарий предлагает лишь имя файла, не выбирает каталог.
        private function clicked(event:MouseEvent):void
        {
            panel.removeEventListener(MouseEvent.MOUSE_DOWN, clicked);
            beginSave(event.localX >= 16, event.localY >= 16 ? 0 : 4);
        }


        // EN: Saving is an ordinary application method, not gated by physical input.
        // RU: Запись — обычный метод приложения, не зависящий от физического ввода.
        private function beginSave(cancel:Boolean, count:int):void
        {
            cancelOnOpen = cancel;
            size = count;
            var bytes:ByteArray = new ByteArray();
            if (size != 0)
            {
                bytes.writeByte(65);
                bytes.writeByte(0);
                bytes.writeByte(66);
                bytes.writeByte(255);
                bytes.position = 2;
            }
            try
            {
                file.save(bytes, "snapshot.bin");
                if (size && bytes.position != 2)
                {
                    fail();
                }
                bytes.length = 0;
            }
            catch (error:Error)
            {
                fail();
            }
        }


        // EN: Validate metadata selected by the native chooser.
        // RU: Проверить метаданные выбора нативного диалога.
        private function selected(event:Event):void
        {
            if (++selectedCount != 1 || event.target !== file || file.name != "snapshot.bin" || file.size != size)
            {
                fail();
            }
        }


        // EN: OPEN occurs after SELECT and can fence a worker before publication.
        // RU: OPEN следует после SELECT и может отменить поток до публикации.
        private function opened(event:Event):void
        {
            if (++openedCount != 1 || selectedCount != 1 || event.target !== file)
            {
                fail();
                return;
            }
            if (cancelOnOpen)
            {
                file.cancel();
            }
        }


        // EN: Check monotonic progress against the accepted snapshot size.
        // RU: Проверить монотонный прогресс по принятому размеру снимка.
        private function progress(event:ProgressEvent):void
        {
            if (cancelOnOpen || openedCount != 1 || event.bytesTotal != size ||
                event.bytesLoaded < received || event.bytesLoaded > size)
            {
                fail();
            }
            received = event.bytesLoaded;
        }


        // EN: COMPLETE means owner publication succeeded. The native harness checks disk bytes.
        // RU: COMPLETE означает успешную публикацию владельцем. Хост проверяет байты файла.
        private function complete(event:Event):void
        {
            if (++completedCount != 1 || cancelOnOpen || openedCount != 1 || received != size || event.target !== file)
            {
                fail();
                return;
            }
            if (!failed)
            {
                paint(0x18C46D);
            }
        }


        // EN: Wait several ticks after script cancellation to detect stale events.
        // RU: Подождать несколько тиков после отмены для выявления старых событий.
        private function settle(event:Event):void
        {
            if (!failed && cancelOnOpen && openedCount == 1 && ++settled == 4)
            {
                if (completedCount)
                {
                    fail();
                }
                else
                {
                    paint(0xE2A846);
                }
            }
        }


        // EN: Dismissed chooser never publishes a file. / RU: Отмена диалога не публикует файл.
        private function dismissed(event:Event):void
        {
            if (!failed && !selectedCount && !openedCount && !completedCount)
            {
                paint(0xE2A846);
            }
            else
            {
                fail();
            }
        }


        // EN: Unexpected I/O/security event is a sticky failure.
        // RU: Неожиданное событие I/O/security — необратимая ошибка.
        private function denied(event:Event):void
        {
            fail();
        }


        // EN: Show red, never mask an earlier failure. / RU: Красный, ошибка не скрывается.
        private function fail():void
        {
            failed = true;
            paint(0xC9143B);
        }
    }
}
