// Copyright (c) 2026 bhgv
// EN: Verify TextFormat coercions, nullable values and detached tabs in SWF 9.
// RU: Проверить преобразования TextFormat, значения null и независимые табуляции в SWF 9.
package demo
{
    import flash.display.Sprite;
    import flash.text.TextFormat;


    // EN: Exercise format values independently of installed fonts.
    // RU: Проверить значения формата независимо от установленных шрифтов.
    public final class Player9TextFormatMovie extends Sprite
    {
        // EN: Compare constructor defaults and all thirteen populated constructor inputs.
        // RU: Сверить значения по умолчанию и все тринадцать аргументов конструктора.
        public function Player9TextFormatMovie()
        {
            var empty:TextFormat = new TextFormat();
            trace("default", empty.font, empty.size, empty.color, empty.kerning, empty.display, empty.tabStops);
            var format:TextFormat = new TextFormat("_sans", 12.5, 0x123456, true, false, true,
                "page.html", "_self", "center", 1.5, 2.5, -2.5, 3.5);
            trace("constructor", format.font, format.size, format.color, format.bold, format.italic, format.underline,
                format.url, format.target, format.align, format.leftMargin, format.rightMargin, format.indent, format.leading);
            changes(format);
            tabs(format);
            options(format);
        }


        // EN: Check computed writes, primitive coercions and a scripted conversion callback.
        // RU: Проверить вычисляемые записи, приведение примитивов и скриптовое преобразование.
        private function changes(format:TextFormat):void
        {
            var cases:Array = [
                ["font", "_typewriter", "_typewriter"], ["size", 15.5, 16], ["color", 4294967295, -1],
                ["bold", 0, false], ["italic", "yes", true], ["underline", null, null],
                ["url", 42, "42"], ["target", "_blank", "_blank"], ["align", "right", "right"],
                ["leftMargin", 8.5, 8], ["rightMargin", 9.5, 10], ["indent", -4.5, -4],
                ["leading", -5.5, -6], ["blockIndent", 7.5, 8], ["bullet", "true", true],
                ["kerning", 1, true], ["letterSpacing", -1.25, -1.25]
            ];
            for each (var item:Array in cases)
            {
                var name:String = item[0];
                format[name] = item[1];
                if (format[name] !== item[2])
                {
                    throw new Error("Incorrect TextFormat." + name);
                }
            }
            trace("computed", cases.length);
            var converted:int = 0;
            format.size = {valueOf: function():Number
                {
                    ++converted;
                    return 20.5;
                }};
            trace("object", format.size, converted);
            format.size = Infinity;
            trace("bounds", format.size);
            format.kerning = undefined;
            trace("reset", format.kerning);
        }


        // EN: Keep an independent snapshot of normalized tab positions, including a hole.
        // RU: Хранить независимый снимок нормированных позиций, включая пропущенный индекс.
        private function tabs(format:TextFormat):void
        {
            var source:Array = new Array(4);
            source[0] = 2.5;
            source[2] = "3.5";
            source[3] = -3.5;
            format.tabStops = source;
            source[0] = 9;
            var detached:Array = format.tabStops;
            detached[2] = 90;
            trace("tabs", detached !== source, format.tabStops !== detached, format.tabStops.join(","));
            format.tabStops = null;
            trace("clear tabs", format.tabStops);
        }


        // EN: Check valid and invalid display and alignment assignments.
        // RU: Проверить допустимые и недопустимые значения display и align.
        private function options(format:TextFormat):void
        {
            format.display = "none";
            trace("display", format.display);
            format.display = "unknown";
            trace("unknown", format.display);
            format.display = "inline";
            try
            {
                format.display = null;
                throw new Error("Accepted null display");
            }
            catch (displayError:TypeError)
            {
                trace("display error", displayError.errorID, format.display);
            }
            try
            {
                format.align = "unknown";
                throw new Error("Accepted unknown align");
            }
            catch (alignError:ArgumentError)
            {
                trace("align error", alignError.errorID, format.align);
            }
        }
    }
}
