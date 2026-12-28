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
            var tool:* = new VectorPath();
            this.pen = tool;
            var surface:* = this;
            tool.bind(surface, 1, 0x116c82, 4, "", 0);
            this.addEventListener("mouseDown", this.begin);
            this.addEventListener("mouseMove", this.move);
            this.addEventListener("mouseUp", this.release);
            this.addEventListener("keyDown", this.key);
        }

        // EN: Start a new anchor. RU: Начать новую опору.
        private function begin(event:*):void {
            var tool:* = this.pen;
            var owner:* = this.stage;
            if (owner != null) {
                owner.focus = this;
            }
            tool.begin(event.stageX, event.stageY, 1);
        }

        // EN: Drag the outgoing handle. RU: Перемещать исходящую ручку.
        private function move(event:*):void {
            var tool:* = this.pen;
            tool.move(event.stageX, event.stageY, null);
        }

        // EN: Closing on the first anchor finishes the path.
        // RU: Замыкание на первой опоре завершает контур.
        private function release(event:*):void {
            var tool:* = this.pen;
            this.commit(tool.release());
        }

        // EN: Accept an open path or discard the draft. RU: Принять открытый контур или сбросить эскиз.
        private function key(event:*):void {
            var tool:* = this.pen;
            if (event.keyCode == 13) {
                this.commit(tool.finish());
            } else if (event.keyCode == 27) {
                tool.reset();
            }
        }

        // EN: Keep the finished path visible while the next draft is edited.
        // RU: Сохранить готовый контур на экране при работе со следующим эскизом.
        private function commit(value:String):void {
            var owner:* = this;
            var ink:* = this.graphics;
            var changed:* = new Event("change");
            var parts:* = value.split(" ");
            var x:Number = 0;
            var y:Number = 0;
            var i:int = 0;
            var verb:String = "";
            var handles:* = null;
            if (value != "") {
                this.path = value;
                ink.lineStyle(3, 0x116c82);
                while (i < parts.length) {
                    verb = parts[i];
                    i += 1;
                    if (verb == "Z") {
                        break;
                    }
                    if (verb == "C") {
                        handles = [Number(parts[i]), Number(parts[i+1]), Number(parts[i+2]), Number(parts[i+3])];
                        i += 4;
                        VectorDrawing.strokeCubic(ink, x, y, Number(parts[i]), Number(parts[i+1]), handles);
                    } else if (verb == "M") {
                        ink.moveTo(Number(parts[i]), Number(parts[i+1]));
                    } else {
                        ink.lineTo(Number(parts[i]), Number(parts[i+1]));
                    }
                    x = Number(parts[i]);
                    y = Number(parts[i + 1]);
                    i += 2;
                }
                owner.dispatchEvent(changed);
            }
        }
    }
}
