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
        private var images:* = [];  // EN/RU: Current icon page / значки текущей страницы.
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
            ExternalInterface.addCallback("preview",this.preview);
            ui.refresh();
        }


        // EN: Return copied display values for the visible span. Keep native
        // multi-selection state in the original host and leave metadata there.
        // RU: Вернуть копии полей видимых строк. Множественный выбор и метаданные
        // остаются у исходного владельца в хосте.
        public function snapshot():* {
            var rows:* = [];
            var images:* = this.images;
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
                    ExternalInterface.call("folder",i),ExternalInterface.call("marked",i),
                    i < images.length ? images[i] : null]);
            }
            return [ExternalInterface.call("path"),ExternalInterface.call("mask"),count,first,rows,
                order,ExternalInterface.call("recursive"),ExternalInterface.call("note"),ExternalInterface.call("maskFocus"),
                ExternalInterface.call("directory")];
        }


        // EN: Forward a validated UI command and its text to the private host.
        // RU: Передать проверенную команду интерфейса и её текст закрытому хосту.
        public function edit(key:String, value:String):void {
            if (!ExternalInterface.call("edit",key,value)) {
                this.images = [];
            }
        }


        // EN: Receive one visible row and its borrowed Base64 from the
        // private player. Never expose the source to the application movie.
        // RU: Получить номер видимой строки и Base64 от отдельного плеера.
        // Не передавать исходные данные фильму приложения.
        private function preview(index:Number, data:String):void {
            var images:* = this.images;
            var ui:* = this.view;
            var picture:* = FileRowView.raster(data);
            if (picture != null) {
                images[index] = picture;
                ui.refresh();
            }
        }


        // EN: Reuse the dialog's row quantization for physical SDL gestures.
        // RU: Применить общий шаг строк к физическим жестам SDL.
        private function command(key:String, value:String):void {
            var ui:* = this.view;
            ui.command(key,value);
        }
    }
}
