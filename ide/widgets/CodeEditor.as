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
            var input:* = this.field;
            this.clearColors(input, input.text);
            this.recheck = true;
        }

        // EN: Give the field native keyboard focus. RU: Передать полю фокус клавиатуры.
        private function focusInput(event:*):void {
            var owner:* = this.stage;
            if (owner != null) {
                owner.focus = this.field;
            }
        }

        // EN: Allow one batch per frame. RU: До одного пакета на кадр.
        private function paint(event:*):void {
            var input:* = this.field;
            var text:String = "";
            if (this.recheck) {
                this.recheck = false;
                text = input.text;
                this.apply(text, this.lex(text));
                return;
            }
            this.paintAnalysis();
        }

        // EN: Read the current draft. RU: Получить текущий черновик.
        public function draft():String {
            var input:* = this.field;
            return input.text;
        }

        // EN: Accept only complete, in-bounds records from the IDE analyzer.
        // RU: Принимать только полные записи анализатора IDE в пределах текста.
        public function apply(snapshot:String, wire:String):Boolean {
            var input:* = this.field;
            var ranges:Array = this.ranges;
            var kinds:String = "2345";
            var hex:String = "0123456789abcdefABCDEF";
            var i:int = 0;
            var k:int = 0;
            var start:Number = 0;
            var end:Number = 0;
            if (snapshot != input.text || wire.length % 17 != 0 || wire.length > 69632) {
                return false;
            }
            for (i = 0; i < wire.length; i += 17) {
                if (kinds.indexOf(wire.charAt(i)) < 0) {
                    return false;
                }
                for (k = 1; k <= 16; ++k) {
                    if (hex.indexOf(wire.charAt(i + k)) < 0) {
                        return false;
                    }
                }
                start = Number("0x" + wire.substr(i + 1, 8));
                end = Number("0x" + wire.substr(i + 9, 8));
                if (start >= end || end > snapshot.length) {
                    return false;
                }
            }
            this.recheck = false;
            this.clearColors(input, snapshot);
            ranges = this.ranges;
            ranges.push(wire);
            this.paintAnalysis();
            return true;
        }

        // EN: Encode one UTF-16 range boundary as eight hexadecimal digits.
        // RU: Записать границу UTF-16 восемью цифрами шестнадцатеричного числа.
        private function word(value:int):String {
            var number:* = value;
            var result:String = number.toString(16);
            var zeroes:String = "00000000";
            return zeroes.substr(result.length) + result;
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
            var output:Array = [];
            var i:int = 0;
            var start:int = 0;
            var end:int = 0;
            var ch:String = "";
            var kind:String = "";
            var next:String = "";
            var token:String = "";
            var code:Number = 0;
            var keywords:String = "|var|function|return|public|private|class|if|else|while|for|new|import|package|";
            if (text.length > 16384) {
                return "";
            }
            while (i < text.length && output.length < 4096) {
                start = i;
                ch = text.charAt(i);
                code = ch.charCodeAt(0);
                kind = "";
                i += 1;
                if (ch == "/" && text.charAt(i) == "/") {
                    kind = "5";
                    while (i < text.length && text.charAt(i) != "\n") {
                        ++i;
                    }
                } else if (ch == "/" && text.charAt(i) == "*") {
                    kind = "5";
                    end = text.indexOf("*/", i + 1);
                    i = end < 0 ? text.length : end + 2;
                } else if (code == 34 || code == 39) {
                    kind = "3";
                    while (i < text.length) {
                        next = text.charAt(i);
                        i += 1;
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
                    token = text.substring(start, i);
                    if (code >= 48 && code <= 57) {
                        kind = "4";
                    } else if (keywords.indexOf("|" + token + "|") >= 0) {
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
