/* Copyright (c) 2026 bhgv
 * EN: Check scripted focus redirection and button cursor preferences in SWF 9.
 * RU: Проверить вложенную смену фокуса и настройки курсора кнопок в SWF 9.
 */
package demo
{
    import flash.display.InteractiveObject;
    import flash.display.MovieClip;
    import flash.display.SimpleButton;
    import flash.display.Sprite;
    import flash.events.FocusEvent;

    public class FocusReentrantMovie extends MovieClip
    {
        private var first:Sprite = new Sprite(); // Starts with focus.
        private var proposed:Sprite = new Sprite(); // Outer Stage.focus assignment.
        private var alternate:Sprite = new Sprite(); // Nested Stage.focus assignment.


        /* EN: Prepare three endpoints and redirect the second focus assignment.
         * RU: Подготовить три получателя и перенаправить второе присваивание фокуса. */
        public function FocusReentrantMovie()
        {
            var button:SimpleButton = new SimpleButton();
            trace("cursor defaults", first.useHandCursor, useHandCursor, button.useHandCursor);
            first.useHandCursor = false;
            useHandCursor = false;
            button.useHandCursor = false;
            trace("cursor preferences", first.useHandCursor, useHandCursor, button.useHandCursor);

            first.name = "first";
            proposed.name = "proposed";
            alternate.name = "alternate";
            addChild(first);
            addChild(proposed);
            addChild(alternate);
            stage.addEventListener(FocusEvent.FOCUS_IN, report);
            stage.addEventListener(FocusEvent.FOCUS_OUT, report);
            stage.focus = first;
            first.addEventListener(FocusEvent.FOCUS_OUT, redirect);
            stage.focus = proposed;
            trace("final focus", stage.focus.name);
        }


        /* EN: Assign a third object while the first object's focus-out event is active.
         * RU: Выбрать третий объект во время обработки потери фокуса первым. */
        private function redirect(event:FocusEvent):void
        {
            stage.focus = alternate;
        }


        /* EN: Capture the event endpoints and selected object at the time of delivery.
         * RU: Записать участников события и текущий объект фокуса при доставке. */
        private function report(event:FocusEvent):void
        {
            trace(event.type, InteractiveObject(event.target).name,
                event.relatedObject ? event.relatedObject.name : "null", stage.focus.name);
        }
    }
}
