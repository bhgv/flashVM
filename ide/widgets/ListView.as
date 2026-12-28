// Copyright (c) 2026 bhgv
// EN: Present a page of selectable labels using IDE buttons.
// RU: Вывести страницу выбираемых подписей на кнопках IDE.
package desktop {
    import flash.display.MovieClip;
    import flash.events.Event;

    public final class ListView extends MovieClip {
        private var cells:Array = []; // EN/RU: Reused rows / повторно используемые строки.
        public var selected:int = -1; // EN/RU: Zero-based selection / индекс с нуля.

        // EN: Allocate one visible page. RU: Создать одну видимую страницу.
        public function ListView() {
            super();
            var cells:Array = this.cells;
            var cell:* = null;
            var i:int = 0;
            for (i = 0; i < 10; ++i) {
                cell = new ToolbarButton("", 8 + 32 * i);
                cell.setWidth(560);
                cell.addEventListener("click", this.pick);
                cells.push(cell);
                this.addChild(cell);
            }
            this.show(@LINES@);
        }

        // EN: Reject excess rows before replacing a page. RU: До замены проверить размер страницы.
        public function show(names:Array):Boolean {
            var cells:Array = this.cells;
            var cell:* = null;
            var i:int = 0;
            if (names.length > cells.length) {
                return false;
            }
            this.selected = -1;
            for (i = 0; i < cells.length; ++i) {
                cell = cells[i];
                cell.visible = i < names.length;
                cell.setCaption(cell.visible ? String(names[i]) : "");
                cell.showSelection(false);
            }
            return true;
        }

        // EN: Publish the index after repaint. RU: Сообщить индекс после перерисовки.
        private function pick(event:*):void {
            var owner:* = this;
            var changed:* = new Event("change");
            var cells:Array = this.cells;
            var cell:* = null;
            var i:int = 0;
            for (i = 0; i < cells.length; ++i) {
                cell = cells[i];
                cell.showSelection(event.currentTarget == cell);
                if (event.currentTarget == cell) {
                    this.selected = i;
                }
            }
            owner.dispatchEvent(changed);
        }
    }
}
