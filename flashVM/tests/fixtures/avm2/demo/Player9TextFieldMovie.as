/* Copyright (c) 2026 bhgv
 * EN: Check TextField selection, layout options and native mouse-wheel scrolling.
 * RU: Проверить выделение, параметры раскладки и прокрутку TextField колесом.
 */
package demo
{
    import flash.display.MovieClip;
    import flash.events.Event;
    import flash.events.MouseEvent;
    import flash.text.TextField;

    public class Player9TextFieldMovie extends MovieClip
    {
        /* EN: Prepare overflown fields for the host wheel events after inspecting text properties.
         * RU: Проверить свойства текста и подготовить поля с переполнением к событиям колеса. */
        public function Player9TextFieldMovie()
        {
            var field:TextField = new TextField();
            inspectText(field);
            field.width = 38;
            field.height = 27;
            configureScroll(field);
            addChild(field);
            field.addEventListener(MouseEvent.MOUSE_WHEEL, wheel);
            field.addEventListener(Event.SCROLL, scrolled);

            var fixed:TextField = new TextField();
            fixed.width = 38;
            fixed.height = 27;
            fixed.x = 120;
            configureScroll(fixed);
            fixed.mouseWheelEnabled = false;
            addChild(fixed);
            fixed.addEventListener(MouseEvent.MOUSE_WHEEL, wheel);
            fixed.addEventListener(Event.SCROLL, scrolled);
        }

        /* EN: Verify raw selection under password display and the defaults and mutations of field options.
         * RU: Проверить исходное выделение в режиме пароля, начальные и изменённые параметры поля. */
        private function inspectText(field:TextField):void
        {
            trace("text-defaults|" + field.type + "|" + field.autoSize + "|" + field.selectable + "|" +
                field.embedFonts + "|" + field.multiline + "|" + field.wordWrap + "|" + field.mouseWheelEnabled);
            field.text = "A\uD83D\uDE42 &B";
            field.setSelection(4, 1);
            field.displayAsPassword = true;
            trace("text-selection|" + field.displayAsPassword + "|" + field.selectedText + "|" +
                field.selectedText.length + "|" + field.selectionBeginIndex + "|" + field.selectionEndIndex);
            field.setSelection(3, 3);
            trace("text-caret|" + field.selectedText.length);
            field.displayAsPassword = false;
            field.condenseWhite = true;
            field.htmlText = "<b>a    &lt;b&gt;</b>";
            trace("text-markup|" + field.condenseWhite + "|" + field.text + "|" +
                (field.htmlText.indexOf("&lt;b&gt;") >= 0));
            field.type = "input";
            field.restrict = "A-Z";
            field.maxChars = 3;
            field.selectable = false;
            field.text = "ABCD";
            trace("text-input|" + field.type + "|" + field.restrict + "|" + field.maxChars + "|" +
                field.selectable + "|" + field.text);
            field.restrict = null;
            trace("text-unrestricted|" + (field.restrict === null));
            field.background = true;
            field.backgroundColor = 0xabcdef;
            field.border = true;
            field.borderColor = 0x123456;
            field.textColor = 0x203040;
            trace("text-paint|" + field.background + "|" + field.backgroundColor.toString(16) + "|" +
                field.border + "|" + field.borderColor.toString(16) + "|" + field.textColor.toString(16));
        }

        /* EN: Establish a wider line and more rows than fit, then test clamping of horizontal offsets.
         * RU: Заполнить поле длинной строкой и лишними рядами, затем проверить границы смещения. */
        private function configureScroll(field:TextField):void
        {
            field.multiline = true;
            field.text = "WWWWWWWWWW\rA\rB\rC\rD";
            field.scrollH = 10000;
            trace("text-limits|" + (field.maxScrollH > 0) + "|" + (field.scrollH === field.maxScrollH) + "|" +
                (field.maxScrollV >= 3) + "|" + (field.bottomScrollV < field.numLines) + "|" + field.scrollV);
            field.scrollH = -1;
            trace("text-scroll-start|" + field.scrollH + "|" + field.scrollV);
        }

        /* EN: Check raw input still arrives when default scrolling is disabled.
         * RU: Проверить доставку ввода и при отключённой прокрутке. */
        private function wheel(event:MouseEvent):void
        {
            var field:TextField = event.target as TextField;
            trace("text-wheel|" + field.mouseWheelEnabled + "|" + event.delta + "|" + field.scrollV);
        }

        /* EN: Observe the committed scroll position on the TextField that moved.
         * RU: Прочитать применённую позицию TextField, который был прокручен. */
        private function scrolled(event:Event):void
        {
            var field:TextField = event.target as TextField;
            trace("text-scrolled|" + field.mouseWheelEnabled + "|" + field.scrollV + "|" + event.bubbles);
        }
    }
}
