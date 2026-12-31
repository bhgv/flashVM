// Copyright (c) 2026 bhgv
// EN: Vertical scrollbar shared by chooser layouts; track and thumb are SWF graphics.
// RU: Вертикальная полоса всех видов; дорожка и бегунок нарисованы в SWF.
package desktop {
    import flash.display.Sprite;
    import flash.events.Event;

    public final class FileScroll extends Sprite {
        private var send:Function; // EN/RU: Owner's position callback / обработчик позиции.
        private var maximum:Number = 0; // EN/RU: Maximum start row / последняя начальная строка.
        private var travel:Number = 0; // EN/RU: Thumb travel pixels / ход бегунка.
        private var thumb:Number = 0; // EN/RU: Thumb height / высота бегунка.
        private var top:Number = 0; // EN/RU: Thumb offset / положение бегунка.
        private var grab:Number = 0; // EN/RU: Grab offset / смещение захвата.
        private var held:Boolean = false; // EN/RU: Pointer capture / захват указателя.

        // EN: Install input on the retained control. Owner forwards move/release.
        // RU: Установить ввод на контроле. Владелец передаёт движение/отпускание.
        public function FileScroll(callback:Function) {
            super();
            this.send = callback;
            this.addEventListener("mouseDown", this.press);
        }

        // EN: Map the bounded snapshot onto a 300-pixel vertical track.
        // RU: Отобразить снимок каталога на дорожке высотой 300 пикселей.
        public function update(first:Number, count:Number, page:Number):void {
            this.maximum = Math.max(0, count - page);
            this.thumb = count > page ? Math.max(16, 300 * page / count) : 300;
            this.travel = 300 - this.thumb;
            this.top = this.maximum > 0 ? this.travel * first / this.maximum : 0;
            this.graphics.clear();
            this.graphics.beginFill(0x192b3c);
            this.graphics.drawRect(0, 0, 16, 300);
            this.graphics.endFill();
            this.graphics.beginFill(0x8eabc5);
            this.graphics.drawRect(2, this.top, 12, this.thumb);
            this.graphics.endFill();
        }

        // EN: Preserve the grabbed thumb offset; a track click centers the thumb.
        // RU: Сохранить смещение захвата; щелчок по дорожке центрирует бегунок.
        private function press(event:*):void {
            var local:Number = event.stageY - this.y;
            this.grab = local >= this.top && local <= this.top + this.thumb ?
                local - this.top : this.thumb / 2;
            this.held = true;
            this.move(event);
        }

        // EN: Accept pointer movement in stage coordinates only while held.
        // RU: Принимать движение в координатах сцены только при захвате.
        public function move(event:*):void {
            var position:Number = 0;
            var notify:* = this.send;
            if (this.held && this.travel > 0) {
                position = Math.round(this.maximum *
                    Math.min(this.travel, Math.max(0, event.stageY - this.y - this.grab)) / this.travel);
                notify(position);
            }
        }

        // EN: End the thumb drag, including pointer release outside the track.
        // RU: Завершить перетаскивание при отпускании и за пределами дорожки.
        public function release():void {
            this.held = false;
        }
    }
}
