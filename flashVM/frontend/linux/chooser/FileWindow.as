// Copyright (c) 2026 bhgv
// EN: Trusted desktop file prompt; all visual controls and layout are SWF-owned.
// RU: Доверенный запрос файла; все контролы и компоновка принадлежат SWF.
package desktop {
    import flash.display.MovieClip;
    import flash.display.Sprite;
    import flash.events.Event;
    import flash.external.ExternalInterface;
    import flash.text.TextField;

    public final class FileWindow extends MovieClip {
        private var address:*; // EN/RU: Address field / поле адреса.
        private var mask:*; // EN/RU: Name mask / маска имени.
        private var note:*; // EN/RU: Status or destination / состояние или адрес.
        private var recurse:*; // EN/RU: Recursive search toggle / поиск в подпапках.
        private var rows:Array = []; // EN/RU: Retained cells / ячейки списка.
        private var headers:Array = []; // EN/RU: Sort controls / сортировка.
        private var modes:Array = []; // EN/RU: Layout controls / выбор вида.
        private var scroll:*; // EN/RU: Vertical track / вертикальная полоса.
        private var upload:Boolean = false; // EN/RU: Upload prompt / запрос отправки.
        private var russian:Boolean = false; // EN/RU: Locale / язык.
        private var mode:Number = 0; // EN/RU: Detail, compact, icon / виды.
        private var pan:Number = 0; // EN/RU: Remainder of drag in pixels / остаток движения.

        // EN: Compose one original desktop dialog; omit browsing controls for upload.
        // RU: Собрать диалог; при отправке не создавать элементы просмотра каталога.
        public function FileWindow() {
            super();
            this.upload = ExternalInterface.call("upload");
            this.russian = ExternalInterface.call("russian");
            this.graphics.beginFill(0x293d53);
            this.graphics.drawRect(0, 0, 820, 560);
            this.graphics.endFill();
            this.label(ExternalInterface.call("heading"), 12, 8, 796, 27);
            this.address = this.field(12, 40, 690, 28, this.addressFocus);
            this.note = this.label("", 12, 490, 796, 28);
            var okay:* = this.button(ExternalInterface.call("action"), 628, 523, 86, this.confirm);
            var cancel:* = this.button(ExternalInterface.call("cancelLabel"), 722, 523, 86, this.dismiss);
            var message:* = this.note;
            if (this.upload) {
                message.y = 90;
                message.height = 390;
                message.multiline = true;
                message.wordWrap = true;
            } else {
                this.buildBrowser();
            }
            ExternalInterface.addCallback("command", this.command);
            this.refresh();
        }

        // EN: Reuse the IDE's native-rendered AS ToolbarButton.
        // RU: Переиспользовать кнопку ToolbarButton из AS IDE.
        private function button(caption:String, left:Number, top:Number, w:Number, callback:Function):* {
            var item:* = new ToolbarButton(caption, top);
            item.x = left;
            item.setWidth(w);
            item.addEventListener("click", callback);
            this.addChild(item);
            return item;
        }

        // EN: Make a noninteractive label at a fixed layout position.
        // RU: Создать текстовую подпись без обработки ввода.
        private function label(caption:String, left:Number, top:Number, w:Number, h:Number):* {
            var field:* = new TextField();
            field.text = caption;
            field.textColor = 0xe9eff5;
            field.selectable = false;
            field.mouseEnabled = false;
            field.x = left;
            field.y = top;
            field.width = w;
            field.height = h;
            this.addChild(field);
            return field;
        }

        // EN: A field's wrapper handles focus; its text is owned by the host.
        // RU: Обёртка поля принимает фокус; текст принадлежит хосту.
        private function field(left:Number, top:Number, w:Number, h:Number, callback:Function):* {
            var box:* = new Sprite();
            box.x = left;
            box.y = top;
            box.graphics.beginFill(0x192331);
            box.graphics.drawRect(0, 0, w, h);
            box.graphics.endFill();
            var text:* = new TextField();
            text.textColor = 0xe9eff5;
            text.background = true;
            text.backgroundColor = 0x192331;
            text.x = 2;
            text.y = 2;
            text.width = w - 4;
            text.height = h - 4;
            text.selectable = false;
            text.mouseEnabled = false;
            box.mouseChildren = false;
            box.addChild(text);
            box.addEventListener("click", callback);
            this.addChild(box);
            return text;
        }

        // EN: Build selectors, independent mask, metadata headers and reusable cells.
        // RU: Создать режимы, маску, заголовки метаданных и ячейки списка.
        private function buildBrowser():void {
            this.button(this.russian ? "Перейти" : "Go", 710, 40, 98, this.go);
            this.label(this.russian ? "Маска:" : "Mask:", 12, 77, 65, 24);
            this.mask = this.field(80, 74, 390, 28, this.maskFocus);
            this.recurse = this.button(this.russian ? "Подпапки" : "Subfolders", 478, 74, 156, this.toggleRecursive);
            this.button(this.russian ? "Вверх" : "Parent", 642, 74, 80, this.parentFolder);
            this.button(this.russian ? "Сброс" : "Reset", 730, 74, 78, this.resetMask);
            var choices:* = this.modes;
            var sortButtons:* = this.headers;
            var cells:* = this.rows;
            choices.push(this.button(this.russian ? "Подробно" : "Details", 12, 110, 125, this.layoutChoice));
            choices.push(this.button(this.russian ? "Кратко" : "Compact", 145, 110, 125, this.layoutChoice));
            choices.push(this.button(this.russian ? "Значки" : "Icons", 278, 110, 125, this.layoutChoice));
            var columns:Array = this.russian ? ["Имя", "Тип", "Байты", "Изменён"] : ["Name", "Type", "Bytes", "Modified"];
            var left:Array = [12, 348, 446, 582];
            var widths:Array = [332, 94, 132, 206];
            var row:* = null;
            for (var i:Number = 0; i < 4; i = i + 1) {
                sortButtons.push(this.button(columns[i], left[i], 145, widths[i], this.sortChoice));
            }
            for (i = 0; i < 30; i = i + 1) {
                row = new FileRowView();
                row.addEventListener("click", this.choose);
                cells.push(row);
                this.addChild(row);
            }
            this.scroll = new FileScroll(this.scrollPosition);
            var bar:* = this.scroll;
            bar.x = 792;
            bar.y = 176;
            this.addChild(bar);
            this.addEventListener("mouseMove", this.moveScroll);
            this.addEventListener("mouseUp", this.releaseScroll);
            this.placeRows();
        }

        // EN: Relayout cells for details, two columns or six icon columns.
        // RU: Разместить строки подробно, в две колонки или шесть колонок значков.
        private function placeRows():void {
            var list:* = this.rows;
            var modes:* = this.modes;
            var modeButton:* = null;
            var row:* = null;
            for (var i:Number = 0; i < modes.length; i = i + 1) {
                modeButton = modes[i];
                modeButton.showSelection(i == this.mode);
            }
            for (i = 0; i < list.length; i = i + 1) {
                row = list[i];
                row.layout(this.mode);
                row.x = 12 + (this.mode == 1 ? Math.floor(i / 15) * 389 :
                    this.mode == 2 ? (i % 6) * 129 : 0);
                row.y = 176 + (this.mode == 2 ? Math.floor(i / 6) * 75 : (i % 15) * 20);
            }
        }

        // EN: Copy current fields, row metadata and scrollbar state after a command.
        // RU: Копировать поля, метаданные строк и положение бегунка после команды.
        private function refresh():void {
            var path:* = this.address;
            var status:* = this.note;
            path.text = ExternalInterface.call("path");
            path.scrollH = path.maxScrollH;
            status.text = ExternalInterface.call("note");
            if (this.upload) {
                return;
            }
            var input:* = this.mask;
            var recursive:* = this.recurse;
            var bar:* = this.scroll;
            var maskActive:Boolean = ExternalInterface.call("maskFocus");
            input.text = ExternalInterface.call("mask");
            input.scrollH = input.maxScrollH;
            input.backgroundColor = maskActive ? 0x3e5770 : 0x192331;
            path.backgroundColor = maskActive ? 0x192331 : 0x3e5770;
            recursive.showSelection(ExternalInterface.call("recursive"));
            var columns:Array = this.russian ? ["Имя", "Тип", "Байты", "Изменён"] : ["Name", "Type", "Bytes", "Modified"];
            var selected:Number = ExternalInterface.call("sortKey");
            var descending:Boolean = ExternalInterface.call("descending");
            var page:Number = ExternalInterface.call("page");
            var list:* = this.rows;
            var headers:* = this.headers;
            var header:* = null;
            var row:* = null;
            for (var i:Number = 0; i < headers.length; i = i + 1) {
                header = headers[i];
                header.setCaption(columns[i] + (i == selected ? (descending ? " v" : " ^") : ""));
                header.showSelection(i == selected);
            }
            for (i = 0; i < list.length; i = i + 1) {
                row = list[i];
                if (i >= page) {
                    row.visible = false;
                } else {
                    row.show(ExternalInterface.call("row", i), ExternalInterface.call("type", i),
                        ExternalInterface.call("size", i), ExternalInterface.call("date", i),
                        ExternalInterface.call("folder", i), ExternalInterface.call("marked", i), i % 2 == 1);
                }
            }
            bar.update(ExternalInterface.call("first"), ExternalInterface.call("count"), page);
        }

        // EN: Dispatch native input and view commands. Pan is in physical pixels.
        // RU: Передать команды ввода и вида. Панорамирование в пикселях.
        private function command(key:String, value:String):void {
            var step:Number = 0;
            var deltaRows:Number = 0;
            if (key == "pan" && !this.upload) {
                this.pan = this.pan + Number(value);
                step = this.mode == 2 ? 75 : 20;
                deltaRows = this.pan < 0 ? Math.ceil(this.pan / step) : Math.floor(this.pan / step);
                this.pan = this.pan - deltaRows * step;
                if (deltaRows != 0) {
                    ExternalInterface.call("edit", "scroll", String(deltaRows * (this.mode == 2 ? 6 : 1)));
                }
            } else {
                ExternalInterface.call("edit", key, value);
            }
            this.refresh();
        }

        // EN: Select the index in the current snapshot, not the clipped text.
        // RU: Выбирать индекс текущего снимка, а не обрезанный текст.
        private function choose(event:*):void {
            var list:* = this.rows;
            for (var i:Number = 0; i < list.length; i = i + 1) {
                if (event.currentTarget == list[i]) {
                    this.command("row", String(i));
                    return;
                }
            }
        }

        // EN: Select a presentation without changing the model or selection.
        // RU: Сменить представление без изменения модели и выбора.
        private function layoutChoice(event:*):void {
            var buttons:* = this.modes;
            for (var i:Number = 0; i < buttons.length; i = i + 1) {
                if (event.currentTarget == buttons[i]) {
                    this.mode = i;
                    this.pan = 0;
                    this.placeRows();
                    this.command("layout", String(i));
                    return;
                }
            }
        }

        // EN: Re-click an active heading to reverse its direction.
        // RU: Повторный щелчок по заголовку меняет направление.
        private function sortChoice(event:*):void {
            var buttons:* = this.headers;
            for (var i:Number = 0; i < buttons.length; i = i + 1) {
                if (event.currentTarget == buttons[i]) {
                    this.command("sort", String(i));
                    return;
                }
            }
        }

        // EN: Forward a clamped scrollbar target / RU: Передать позицию бегунка.
        private function scrollPosition(position:Number):void {
            this.command("position", String(position));
        }

        // EN: Forward motion during track capture / RU: Передать движение при захвате.
        private function moveScroll(event:*):void {
            var bar:* = this.scroll;
            bar.move(event);
        }

        // EN: End capture / RU: Завершить захват.
        private function releaseScroll(event:*):void {
            var bar:* = this.scroll;
            bar.release();
        }

        // EN: Focus address / RU: Активировать адрес.
        private function addressFocus(event:*):void {
            this.command("focus", "address");
        }

        // EN: Focus mask / RU: Активировать маску.
        private function maskFocus(event:*):void {
            this.command("focus", "mask");
        }

        // EN: Navigate typed address / RU: Перейти по адресу.
        private function go(event:*):void {
            this.command("go", "");
        }

        // EN: Toggle subfolder search / RU: Переключить поиск в подпапках.
        private function toggleRecursive(event:*):void {
            this.command("recursive", "");
        }

        // EN: Clear only the search mask / RU: Очистить только маску.
        private function resetMask(event:*):void {
            this.command("focus", "mask");
            this.command("clear", "");
        }

        // EN: Confirm the selection / RU: Подтвердить выбор.
        private function confirm(event:*):void {
            this.command("accept", "");
        }

        // EN: Cancel without granting a path / RU: Отменить без выдачи пути.
        private function dismiss(event:*):void {
            this.command("cancel", "");
        }

        // EN: Go up one folder / RU: Перейти на каталог выше.
        private function parentFolder(event:*):void {
            this.command("parent", "");
        }
    }
}
