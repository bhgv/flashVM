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
            for (var i:int = 0; i < 10; ++i) {
                var cell:ToolbarButton = new ToolbarButton("", 8 + 32 * i);
                cell.setWidth(560);
                cell.addEventListener("click", this.pick);
                this.cells.push(cell);
                this.addChild(cell);
            }
            this.show(@LINES@);
        }

        // EN: Reject excess rows before replacing a page. RU: До замены проверить размер страницы.
        public function show(names:Array):Boolean {
            if (names.length > this.cells.length) {
                return false;
            }
            this.selected = -1;
            for (var i:int = 0; i < this.cells.length; ++i) {
                var cell:ToolbarButton = this.cells[i];
                cell.visible = i < names.length;
                cell.setCaption(cell.visible ? String(names[i]) : "");
                cell.showSelection(false);
            }
            return true;
        }

        // EN: Publish the index after repaint. RU: Сообщить индекс после перерисовки.
        private function pick(event:*):void {
            for (var i:int = 0; i < this.cells.length; ++i) {
                var cell:ToolbarButton = this.cells[i];
                cell.showSelection(event.currentTarget == cell);
                if (event.currentTarget == cell) {
                    this.selected = i;
                }
            }
            this.dispatchEvent(new Event("change"));
        }
    }
}
