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
        private var recheck:Boolean = false; // EN/RU: Local lexer requested / запрос местного анализа.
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
            var format:TextFormat = new TextFormat();
            format.size = 11;
            input.defaultTextFormat = format;
            input.text = @SOURCE@;
            this.addChild(input);
            input.addEventListener("change", this.changed);
            input.addEventListener("mouseDown", this.focusInput);
            this.addEventListener("enterFrame", this.paint);
            this.apply(input.text, this.lex(input.text));
        }

        // EN: Discard stale ranges on the first edit. RU: Снять старые стили при первой правке.
        private function changed(event:*):void {
            this.clearColors(this.field, this.field.text);
            this.recheck = true;
        }

        // EN: Give the field native keyboard focus. RU: Передать полю фокус клавиатуры.
        private function focusInput(event:*):void {
            if (this.stage != null) {
                this.stage.focus = this.field;
            }
        }

        // EN: Allow one batch per frame. RU: До одного пакета на кадр.
        private function paint(event:*):void {
            if (this.recheck) {
                this.recheck = false;
                var text:String = this.field.text;
                this.apply(text, this.lex(text));
                return;
            }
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
            this.recheck = false;
            this.clearColors(this.field, snapshot);
            this.ranges.push(wire);
            this.paintAnalysis();
            return true;
        }

        // EN: Encode one UTF-16 range boundary as eight hexadecimal digits.
        // RU: Записать границу UTF-16 восемью цифрами шестнадцатеричного числа.
        private function word(value:int):String {
            var result:String = value.toString(16);
            return "00000000".substr(result.length) + result;
        }

        // EN: ASCII word characters; other text remains unstyled.
        // RU: Символы слов ASCII; прочий текст сохраняет основной цвет.
        private function wordChar(value:String):Boolean {
            if (value == "") {
                return false;
            }
            var code:Number = value.charCodeAt(0);
            return (code >= 48 && code <= 57) || (code >= 65 && code <= 90) ||
                (code >= 97 && code <= 122) || value == "_" || value == "$";
        }

        // EN: Small local lexer, bounded to 16 Ki UTF-16 units and 4096 records.
        // The IDE analyzer may later replace its colors with a matching full analysis.
        // RU: Малый местный лексер с пределом 16 Ки единиц UTF-16 и 4096 записей.
        // Анализатор IDE может заменить цвета результатом полного анализа того же текста.
        private function lex(text:String):String {
            if (text.length > 16384) {
                return "";
            }
            var output:Array = [];
            var i:int = 0;
            while (i < text.length && output.length < 4096) {
                var start:int = i;
                var ch:String = text.charAt(i++);
                var kind:String = "";
                if (ch == "/" && text.charAt(i) == "/") {
                    kind = "5";
                    while (i < text.length && text.charAt(i) != "\n") {
                        ++i;
                    }
                } else if (ch == "/" && text.charAt(i) == "*") {
                    kind = "5";
                    var end:int = text.indexOf("*/", i + 1);
                    i = end < 0 ? text.length : end + 2;
                } else if (ch == '"' || ch == "'") {
                    kind = "3";
                    while (i < text.length) {
                        var next:String = text.charAt(i++);
                        if (next == ch) {
                            break;
                        }
                        if (next == "\\" && i < text.length) {
                            ++i;
                        }
                    }
                } else if (this.wordChar(ch)) {
                    while (this.wordChar(text.charAt(i))) {
                        ++i;
                    }
                    var token:String = text.substring(start, i);
                    if (ch >= "0" && ch <= "9") {
                        kind = "4";
                    } else if (("|var|function|return|public|private|class|if|else|while|for|new|import|package|"
                                ).indexOf("|" + token + "|") >= 0) {
                        kind = "2";
                    }
                }
                if (kind != "") {
                    output.push(kind + this.word(start) + this.word(i));
                }
            }
            return output.join("");
        }

        // @workspace-paint
    }
}
