// Copyright (c) 2026 bhgv
// EN: Trusted desktop file prompt. Only the private dialog VM has these callbacks.
// RU: Доверенный запрос файла. Эти вызовы доступны только в отдельной VM диалога.
package desktop {
    import flash.display.MovieClip;
    import flash.events.Event;
    import flash.external.ExternalInterface;
    import flash.text.TextField;

    // EN: Build with build.py, which inserts the IDE controls at the marked site.
    // RU: Собирать через build.py, он вставляет элементы IDE на место метки.
    public final class FileWindow extends MovieClip {
        private var heading:*;       // EN/RU: Host title / заголовок хоста.
        private var pathInput:*;     // EN/RU: Editable path / редактируемый путь.
        private var fileProblem:*;   // EN/RU: Status or destination / состояние или адрес.
        private var acceptButton:*;  // EN/RU: Submit / подтвердить.
        private var cancelButton:*;  // EN/RU: Dismiss / закрыть.
        private var rows:Array = []; // EN/RU: One page of entries / страница каталога.
        private var upload:Boolean;  // EN/RU: Separate upload consent / согласие на отправку.

        // EN: Bind the same fields, skin and buttons as WorkspaceDialog.
        // RU: Подключить поля, оформление и кнопки из WorkspaceDialog.
        public function FileWindow() {
            super();
            // @workspace-controls
            this.graphics.beginFill(0x293d53);
            this.graphics.drawRect(0, 149, 426, 290);
            this.graphics.endFill();
            var headingView:* = this.heading;
            var pathView:* = this.pathInput;
            var noteView:* = this.fileProblem;
            var okView:* = this.acceptButton;
            var cancelView:* = this.cancelButton;
            var rowList:Array = this.rows;
            this.upload = ExternalInterface.call("upload");
            headingView.text = ExternalInterface.call("heading");
            okView.setCaption(ExternalInterface.call("action"));
            okView.setWidth(100);
            cancelView.x = 120;
            cancelView.setWidth(100);
            cancelView.setCaption(ExternalInterface.call("cancelLabel"));
            okView.addEventListener("click", this.confirm);
            cancelView.addEventListener("click", this.dismiss);
            pathView.type = "dynamic";
            pathView.selectable = false;
            pathView.mouseEnabled = false;
            var row:* = null;
            var i:int = 0;
            if (this.upload) {
                noteView.height = 286;
                okView.y = 389;
                cancelView.y = 389;
            } else {
                this.navigation("..", 235, this.parentFolder);
                this.navigation("<", 300, this.previous);
                this.navigation(">", 365, this.next);
                for (i = 0; i < 10; ++i) {
                    row = new ToolbarButton("", 144 + i * 29);
                    row.setWidth(406);
                    row.addEventListener("click", this.choose);
                    rowList.push(row);
                    this.addChild(row);
                }
            }
            ExternalInterface.addCallback("command", this.command);
            this.refresh();
        }

        // EN: Keep native input and pointer actions on one AS dispatch path.
        // RU: Обрабатывать ввод хоста и действия мыши одним путём в AS.
        private function navigation(label:String, left:int, callback:Function):void {
            var button:ToolbarButton = new ToolbarButton(label, 107);
            button.x = left;
            button.setWidth(50);
            button.addEventListener("click", callback);
            this.addChild(button);
        }

        // EN: Read plain text only. Keep the end of long paths in view.
        // RU: Читать обычный текст. Показывать конец длинного пути.
        private function refresh():void {
            var pathView:* = this.pathInput;
            var noteView:* = this.fileProblem;
            var rowList:Array = this.rows;
            var row:* = null;
            var label:String = "";
            pathView.text = ExternalInterface.call("path");
            pathView.scrollH = pathView.maxScrollH;
            noteView.text = ExternalInterface.call("note");
            var i:int = 0;
            for (i = 0; i < rowList.length; ++i) {
                label = ExternalInterface.call("row", i);
                row = rowList[i];
                row.visible = label != "";
                row.setCaption(label);
                row.showSelection(ExternalInterface.call("marked", i));
            }
        }

        // EN: The host validates each command against the active operation.
        // RU: Хост проверяет каждую команду для текущей операции.
        private function command(key:String, value:String):void {
            ExternalInterface.call("edit", key, value);
            this.refresh();
        }

        // EN: Select the displayed entry by index, never by its clipped label.
        // RU: Выбирать элемент по индексу, а не по обрезанной подписи.
        private function choose(event:Event):void {
            var rowList:Array = this.rows;
            var i:int = 0;
            for (i = 0; i < rowList.length; ++i) {
                if (event.currentTarget == rowList[i]) {
                    this.command("row", String(i));
                    return;
                }
            }
        }

        // EN: Confirm the displayed request. RU: Подтвердить показанный запрос.
        private function confirm(event:Event):void {
            this.command("accept", "");
        }

        // EN: Dismiss without granting a file. RU: Закрыть без выдачи файла.
        private function dismiss(event:Event):void {
            this.command("cancel", "");
        }

        // EN: Go up one level. RU: Перейти на уровень выше.
        private function parentFolder(event:Event):void {
            this.command("parent", "");
        }

        // EN: Previous page. RU: Предыдущая страница.
        private function previous(event:Event):void {
            this.command("previous", "");
        }

        // EN: Next page. RU: Следующая страница.
        private function next(event:Event):void {
            this.command("next", "");
        }
    }
}
