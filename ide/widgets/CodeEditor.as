// Copyright (c) 2026 bhgv
// EN: Edit plain text and apply IDE syntax ranges to an exact draft.
// RU: Редактировать текст и применять диапазоны IDE к точному черновику.
package desktop {
    import flash.display.MovieClip;
    import flash.text.TextField;
    import flash.text.TextFormat;

    public final class CodeEditor extends MovieClip {
        private var field:*; // EN/RU: Owns input and selection / поле ввода и выделение.
        private var paintedText:String; // EN/RU: Analyzed snapshot / разобранный снимок.
        private var ranges:Array = []; // EN/RU: Pending style batches / пакеты стилей.

        // EN: Seed the editable example and apply its initial analysis.
        // RU: Поместить пример в редактор и применить начальный анализ.
        public function CodeEditor() {
            super();
            var input:* = new TextField();
            this.field = input;
            input.type = "input";
            input.multiline = true;
            input.width = 580;
            input.height = 340;
            input.background = true;
            input.backgroundColor = 0xf7faff;
            input.text = @SOURCE@;
            this.addChild(input);
            input.addEventListener("change", this.changed);
            this.addEventListener("enterFrame", this.paint);
            this.apply(input.text, @RANGES@);
        }

        // EN: Discard stale ranges on the first edit. RU: Снять старые стили при первой правке.
        private function changed(event:*):void {
            this.clearColors(this.field, this.field.text);
        }

        // EN: Allow one batch per frame. RU: До одного пакета на кадр.
        private function paint(event:*):void {
            this.paintAnalysis();
        }

        // EN: Read the current draft. RU: Получить текущий черновик.
        public function draft():String {
            return this.field.text;
        }

        // EN: Accept only complete, in-bounds records from the IDE analyzer.
        // RU: Принимать только полные записи анализатора IDE в пределах текста.
        public function apply(snapshot:String, wire:String):Boolean {
            if (snapshot != this.field.text || wire.length % 17 != 0 || wire.length > 69632) {
                return false;
            }
            for (var i:int = 0; i < wire.length; i += 17) {
                if ("2345".indexOf(wire.charAt(i)) < 0) {
                    return false;
                }
                for (var k:int = 1; k <= 16; ++k) {
                    if ("0123456789abcdefABCDEF".indexOf(wire.charAt(i + k)) < 0) {
                        return false;
                    }
                }
                var start:Number = Number("0x" + wire.substr(i + 1, 8));
                var end:Number = Number("0x" + wire.substr(i + 9, 8));
                if (start >= end || end > snapshot.length) {
                    return false;
                }
            }
            this.clearColors(this.field, snapshot);
            this.ranges.push(wire);
            this.paintAnalysis();
            return true;
        }

        // @workspace-paint
    }
}
