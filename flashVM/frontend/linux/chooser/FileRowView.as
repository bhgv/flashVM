// Copyright (c) 2026 bhgv
// EN: Reusable file cell: detailed columns, compact name or category icon.
// RU: Переиспользуемая ячейка: подробности, краткое имя или значок типа.
package desktop {
    import flash.display.Sprite;
    import flash.text.TextField;

    public final class FileRowView extends Sprite {
        private var labels:Array = []; // EN/RU: Reused labels / поля текста.
        private var mode:Number = 0; // EN/RU: Display layout / вид списка.

        // EN: Create cell labels once; all pointer actions target the cell.
        // RU: Создать поля один раз, направлять события в ячейку.
        public function FileRowView() {
            super();
            this.mouseChildren = false;
            var field:* = null;
            var cells:* = this.labels;
            for (var i:Number = 0; i < 4; i = i + 1) {
                field = new TextField();
                field.textColor = 0x182b3d;
                field.selectable = false;
                field.mouseEnabled = false;
                cells.push(field);
                this.addChild(field);
            }
        }

        // EN: Reposition the four fields for the chosen presentation.
        // RU: Разместить четыре поля для выбранного представления.
        public function layout(view:Number):void {
            this.mode = view;
            var fields:* = this.labels;
            if (view == 0) {
                this.place(fields[0], 24, 0, 310, 20);
                this.place(fields[1], 340, 0, 90, 20);
                this.place(fields[2], 438, 0, 128, 20);
                this.place(fields[3], 574, 0, 196, 20);
            } else if (view == 1) {
                this.place(fields[0], 24, 0, 352, 20);
            } else {
                this.place(fields[0], 3, 43, 122, 22);
                this.place(fields[1], 40, 16, 48, 20);
            }
            var field:* = null;
            for (var i:Number = 1; i < 4; i = i + 1) {
                field = fields[i];
                field.visible = view == 0 || (view == 2 && i == 1);
            }
        }

        // EN: Place one retained text field in stage pixels.
        // RU: Разместить поле в пикселях сцены.
        private function place(field:*, left:Number, top:Number, w:Number, h:Number):void {
            field.x = left;
            field.y = top;
            field.width = w;
            field.height = h;
        }

        // EN: Fill the cell from copied text; icons indicate type, not file contents.
        // RU: Заполнить ячейку копиями текста; значок означает тип, а не содержимое.
        public function show(name:String, kind:String, size:String, date:String, folder:Boolean,
                marked:Boolean, stripe:Boolean):void {
            var fields:* = this.labels;
            var title:* = fields[0];
            var typeLabel:* = fields[1];
            var sizeLabel:* = fields[2];
            var dateLabel:* = fields[3];
            this.visible = name != "";
            if (!this.visible) {
                return;
            }
            title.text = name;
            typeLabel.text = this.mode == 2 ? (folder ? "" : kind.toUpperCase()) : kind;
            sizeLabel.text = size;
            dateLabel.text = date;
            var w:Number = this.mode == 0 ? 778 : this.mode == 1 ? 386 : 128;
            var h:Number = this.mode == 2 ? 72 : 19;
            var large:Boolean = this.mode == 2;
            var ix:Number = large ? 48 : 5;
            var iy:Number = large ? 7 : 4;
            var icon:Number = large ? 30 : 12;
            var extension:String = kind.toLowerCase();
            var color:Number = extension == "png" || extension == "jpg" || extension == "jpeg" || extension == "gif" ?
                0x60a484 : extension == "swf" || extension == "as" || extension == "dis" ? 0x9576bc :
                extension == "mp3" || extension == "wav" || extension == "ogg" ? 0xcf8058 : 0x7198bd;
            this.graphics.clear();
            this.graphics.beginFill(marked ? 0x9ccaf4 : stripe ? 0xe9eff5 : 0xf8fafc);
            this.graphics.drawRect(0, 0, w, h);
            this.graphics.endFill();
            this.graphics.beginFill(folder ? 0xc98d36 : color);
            this.graphics.drawRect(ix, iy + icon / 4, icon, icon * 3 / 4);
            this.graphics.endFill();
            this.graphics.beginFill(folder ? 0xe7b859 : 0xc2d5e5);
            this.graphics.drawRect(ix, iy, folder ? icon * 0.6 : icon * 0.8, folder ? icon / 3 : icon / 2);
            this.graphics.endFill();
        }
    }
}
