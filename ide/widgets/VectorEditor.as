// Copyright (c) 2026 bhgv
// EN: Reuse the workspace pen on a local stage, exposing completed SVG path data.
// RU: Использовать перо рабочей области на отдельной сцене и выдавать готовый контур SVG.
package desktop {
    import flash.display.MovieClip;
    import flash.events.Event;

    public final class VectorEditor extends MovieClip {
        private var pen:VectorPath; // EN/RU: Live path and handles / контур и ручки.
        public var path:String = ""; // EN/RU: Last committed path / последний готовый контур.

        // EN: Bind the pen without a timeline. RU: Привязать перо без шкалы кадров.
        public function VectorEditor() {
            super();
            this.graphics.beginFill(0xf7faff);
            this.graphics.drawRect(0, 0, 580, 340);
            this.graphics.endFill();
            this.tabEnabled = true;
            this.pen = new VectorPath();
            this.pen.bind(this, 1, 0x116c82, 4, "", 0);
            this.addEventListener("mouseDown", this.begin);
            this.addEventListener("mouseMove", this.move);
            this.addEventListener("mouseUp", this.release);
            this.addEventListener("keyDown", this.key);
        }

        // EN: Start a new anchor. RU: Начать новую опору.
        private function begin(event:*):void {
            if (this.stage != null) {
                this.stage.focus = this;
            }
            this.pen.begin(event.stageX, event.stageY, 1);
        }

        // EN: Drag the outgoing handle. RU: Перемещать исходящую ручку.
        private function move(event:*):void {
            this.pen.move(event.stageX, event.stageY, null);
        }

        // EN: Closing on the first anchor finishes the path.
        // RU: Замыкание на первой опоре завершает контур.
        private function release(event:*):void {
            this.commit(this.pen.release());
        }

        // EN: Accept an open path or discard the draft. RU: Принять открытый контур или сбросить эскиз.
        private function key(event:*):void {
            if (event.keyCode == 13) {
                this.commit(this.pen.finish());
            } else if (event.keyCode == 27) {
                this.pen.reset();
            }
        }

        // EN: Keep the finished path visible while the next draft is edited.
        // RU: Сохранить готовый контур на экране при работе со следующим эскизом.
        private function commit(value:String):void {
            if (value != "") {
                this.path = value;
                this.graphics.lineStyle(3, 0x116c82);
                var parts:* = value.split(" ");
                var x:Number = 0;
                var y:Number = 0;
                var i:int = 0;
                while (i < parts.length) {
                    var verb:String = parts[i++];
                    if (verb == "Z") {
                        break;
                    }
                    if (verb == "C") {
                        var handles:* = [Number(parts[i]), Number(parts[i+1]), Number(parts[i+2]), Number(parts[i+3])];
                        i += 4;
                        VectorDrawing.strokeCubic(this.graphics, x, y, Number(parts[i]), Number(parts[i+1]), handles);
                    } else if (verb == "M") {
                        this.graphics.moveTo(Number(parts[i]), Number(parts[i+1]));
                    } else {
                        this.graphics.lineTo(Number(parts[i]), Number(parts[i+1]));
                    }
                    x = Number(parts[i++]);
                    y = Number(parts[i++]);
                }
                this.dispatchEvent(new Event("change"));
            }
        }
    }
}
