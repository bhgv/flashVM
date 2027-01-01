// Copyright (c) 2026-2027 bhgv
// EN: SDL data adapter for the common SWF file dialog. Only the trusted
// standalone VM sees this ExternalInterface. The IDE supplies its VFS provider.
// RU: Адаптер данных SDL для общего файлового диалога SWF. ExternalInterface
// доступен только доверенной отдельной VM. IDE подключает собственную VFS.
package desktop {
    import flash.display.MovieClip;
    import flash.external.ExternalInterface;


    // EN: Keep only host transport here. RU: Здесь находится только транспорт хоста.
    public final class FileWindow extends MovieClip {
        private var view:*;          // EN/RU: Common dialog / общий диалог.
        private var upload:Boolean;  // EN/RU: Upload confirmation / подтверждение отправки.


        // EN: Attach the shared widget and register the SDL input callback.
        // RU: Подключить общий виджет и зарегистрировать ввод SDL.
        public function FileWindow() {
            super();
            this.upload = ExternalInterface.call("upload");
            var ui:* = new FileDialog(this,true,ExternalInterface.call("russian"),
                ExternalInterface.call("action"),ExternalInterface.call("heading"),this.upload);
            this.view = ui;
            this.addChild(ui);
            ExternalInterface.addCallback("command",this.command);
            ui.refresh();
        }


        // EN: Return copied display values for the visible span. Keep native
        // multi-selection state in the original host and leave metadata there.
        // RU: Вернуть копии полей видимых строк. Множественный выбор и метаданные
        // остаются у исходного владельца в хосте.
        public function snapshot():* {
            var rows:* = [];
            var page:Number = ExternalInterface.call("page");
            var order:Number = 2*ExternalInterface.call("sortKey");
            var count:Number = ExternalInterface.call("count");
            var first:Number = ExternalInterface.call("first");
            if (ExternalInterface.call("descending")) {
                order = order + 1;
            }
            for (var i:Number = 0; i < page && first+i < count; i = i + 1) {
                rows.push([ExternalInterface.call("row",i),ExternalInterface.call("type",i),
                    ExternalInterface.call("size",i),ExternalInterface.call("date",i),
                    ExternalInterface.call("folder",i),ExternalInterface.call("marked",i)]);
            }
            return [ExternalInterface.call("path"),ExternalInterface.call("mask"),count,first,rows,
                order,ExternalInterface.call("recursive"),ExternalInterface.call("note"),ExternalInterface.call("maskFocus")];
        }


        // EN: Forward a validated UI command and its text to the private host.
        // RU: Передать проверенную команду интерфейса и её текст закрытому хосту.
        public function edit(key:String, value:String):void {
            ExternalInterface.call("edit",key,value);
        }


        // EN: Reuse the dialog's row quantization for physical SDL gestures.
        // RU: Применить общий шаг строк к физическим жестам SDL.
        private function command(key:String, value:String):void {
            var ui:* = this.view;
            ui.command(key,value);
        }
    }
}
