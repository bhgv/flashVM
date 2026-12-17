// Copyright (c) 2026 bhgv
// EN: Exercise character geometry in typed text, scrolling and UTF-16 clusters.
// RU: Проверить геометрию символов, прокрутку и кластеры UTF-16.
package demo
{
    import flash.display.Sprite;
    import flash.geom.Rectangle;
    import flash.text.TextField;
    import flash.text.TextFormat;


    public final class TextCharactersMovie extends Sprite
    {
        // EN: Build a text field with two rows and compare its forward and inverse queries.
        // RU: Создать текстовое поле с двумя строками и сравнить прямые и обратные запросы.
        public function TextCharactersMovie()
        {
            var field:TextField = new TextField();
            field.multiline = true;
            field.width = 120;
            field.defaultTextFormat = new TextFormat("swf9-test", 16);
            field.text = "A🙂 B\r\nCD";
            addChild(field);
            var bounds:Function = field.getCharBoundaries;
            var hit:Function = field.getCharIndexAtPoint;
            var first:Rectangle = bounds(0);
            var emoji:Rectangle = bounds(1);
            var trail:Rectangle = bounds(2);
            var space:Rectangle = bounds(3);
            var second:Rectangle = bounds(7);
            trace("signature", bounds.length, hit.length);
            trace("cluster", first.width > 0, first.height > 0, emoji.equals(trail),
                first.x < emoji.x, emoji.x < space.x, second.y > first.y);
            trace("index", center(hit, first), center(hit, trail), center(hit, space), center(hit, second));
            trace("miss", bounds(-1) === null, bounds(5) === null, bounds(6) === null, bounds(9) === null,
                hit(-1, 0), hit(110, first.y + 1), hit(first.x, NaN));
            trace("paragraph", field.numLines, field.getFirstCharInParagraph(6),
                field.getFirstCharInParagraph(7), field.getParagraphLength(5));
            first.x = -100;
            trace("snapshot", bounds(0).x >= 0);
            field.height = field.getLineMetrics(1).height + 4;
            field.scrollV = 2;
            trace("vertical", center(hit, bounds(7)), bounds(7).y < second.y, center(hit, bounds(0)));
            field.scrollV = 1;
            field.height = 100;
            field.displayAsPassword = true;
            trace("password", center(hit, bounds(2)), center(hit, bounds(7)));
            checkWrap(field, bounds, hit);
            field.wordWrap = false;
            field.width = 120;
            field.text = "e\u0301X";
            trace("combining", bounds(0).equals(bounds(1)), center(hit, bounds(1)), center(hit, bounds(2)));
            field.text = "\u05d0\u05d1";
            trace("rtl", bounds(0).x > bounds(1).x, center(hit, bounds(0)), center(hit, bounds(1)));
            var format:TextFormat = new TextFormat("swf9-test", 17.5, 0x123456);
            format.align = "center";
            field.defaultTextFormat = format;
            var defaults:TextFormat = field.defaultTextFormat;
            trace("format", defaults.size, defaults.color, defaults.align);
        }


        // EN: Confirm the same UTF-16 character is found after horizontal scrolling and wrapping.
        // RU: Проверить тот же индекс UTF-16 после горизонтальной прокрутки и переноса.
        private function checkWrap(field:TextField, bounds:Function, hit:Function):void
        {
            field.displayAsPassword = false;
            field.width = 30;
            field.text = "ABCDEFGHIJKLMNOP";
            var last:Rectangle = bounds(15);
            field.scrollH = field.maxScrollH;
            trace("horizontal", bounds(15).x < last.x, center(hit, bounds(15)));
            field.scrollH = 0;
            field.wordWrap = true;
            trace("wrapped", field.numLines > 1, bounds(4).y > bounds(0).y, center(hit, bounds(4)));
        }


        // EN: Query the center of the copied character rectangle using its retained method.
        // RU: Проверить центр скопированного прямоугольника сохранённым методом.
        private function center(hit:Function, box:Rectangle):int
        {
            return hit(box.x + box.width / 2, box.y + box.height / 2);
        }
    }
}
