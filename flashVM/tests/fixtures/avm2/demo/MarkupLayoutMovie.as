// Copyright (c) 2026 bhgv
// EN: Lay out left and right HTML images beside glyphs and load another image over VFS.
// RU: Разместить изображения HTML слева и справа от текста и загрузить ещё одно через VFS.
package demo
{
    import flash.display.Sprite;
    import flash.events.Event;
    import flash.text.TextField;
    import flash.text.TextFormat;

    [SWF(width="8", height="9")]
    public final class MarkupLayoutMovie extends Sprite
    {
        private var leading:TextField;
        private var trailing:TextField;
        private var external:TextField;
        private var frames:int;


        // EN: Draw the loaded symbol or publish the fields that the host inspects.
        // RU: Нарисовать загруженный символ либо создать поля для проверки на хосте.
        public function MarkupLayoutMovie()
        {
            if (loaderInfo.parameters.role == "icon")
            {
                graphics.beginFill(0x1349C0);
                graphics.drawRect(0, 0, 8, 9);
                graphics.endFill();
                return;
            }
            leading = makeField(0, 0, 80, 42);
            leading.htmlText = "<img id='left' src='demo.Player9HTMLIcon' width='20' height='12' hspace='3' vspace='1'>abc def ghi jkl mno";
            trailing = makeField(86, 0, 42, 14);
            trailing.htmlText = "<img id='right' src='demo.Player9HTMLIcon' width='9' height='15' align='right' hspace='4' vspace='1'>xyz";
            external = makeField(0, 48, 70, 28);
            external.htmlText = "<img src='peer.swf' hspace='0' vspace='0'>remote";
            trace("left flow", leading.getCharBoundaries(1).x >= 28, leading.numLines > 1,
                leading.getImageReference("left") is Player9HTMLIcon);
            trace("right flow", trailing.getCharBoundaries(1).x < 27);
            trace("loading flow", external.getCharBoundaries(1).x < 10);
            addEventListener(Event.ENTER_FRAME, tick);
        }


        // EN: Attach a multiline field whose dimensions and gutter are visible in the test.
        // RU: Добавить многострочное поле с известными размерами для проверки раскладки.
        private function makeField(x:Number, y:Number, width:Number, height:Number):TextField
        {
            var field:TextField = new TextField();
            field.x = x;
            field.y = y;
            field.width = width;
            field.height = height;
            field.defaultTextFormat = new TextFormat("swf9-test", 12, 0x112233);
            field.multiline = true;
            field.wordWrap = true;
            addChild(field);
            return field;
        }


        // EN: Remove all descriptors by assigning the same plain text after the paint checks.
        // RU: Удалить записи изображений присваиванием того же текста после проверки отрисовки.
        private function tick(event:Event):void
        {
            ++frames;
            if (frames == 2)
            {
                trace("loaded flow", external.getCharBoundaries(1).x >= 10);
            }
            if (frames == 4)
            {
                leading.text = leading.text;
                trailing.text = trailing.text;
                external.text = external.text;
                trace("plain flow", leading.getCharBoundaries(1).x < 28, leading.getImageReference("left") === null);
                removeEventListener(Event.ENTER_FRAME, tick);
            }
        }
    }
}
