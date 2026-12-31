// Copyright (c) 2026 bhgv
// EN: Source-authored Stage listeners for two real input authority changes.
// RU: Слушатели Stage для двух настоящих смен источника ввода.
package
{
    import flash.display.MovieClip;
    import flash.events.Event;
    import flash.events.KeyboardEvent;
    import flash.events.MouseEvent;

    public final class InputRouteMovie extends MovieClip
    {
        // EN: Register before the supervisor enables the terminal.
        // RU: Зарегистрировать до допуска терминала супервизором.
        public function InputRouteMovie()
        {
            super();
            this.stop();
            var target:* = this.stage;
            target.addEventListener(KeyboardEvent.KEY_DOWN, this.key);
            target.addEventListener(KeyboardEvent.KEY_UP, this.key);
            target.addEventListener("middleMouseDown", this.mouse);
            target.addEventListener("middleMouseUp", this.mouse);
            target.addEventListener(MouseEvent.MOUSE_DOWN, this.mouse);
            target.addEventListener(MouseEvent.MOUSE_UP, this.mouse);
            target.addEventListener(MouseEvent.CLICK, this.mouse);
            target.addEventListener(Event.CANCEL, this.cancel);
            trace("ROUTE-READY");
        }

        // EN: Observe a key after native dispatch, including orphan releases.
        // RU: Наблюдать клавишу после нативной доставки, включая старые отпускания.
        private function key(event:KeyboardEvent):void
        {
            trace("ROUTE-" + event.type + "-" + String(event.keyCode));
        }

        // EN: Report button transitions; cancellations must not invent clicks.
        // RU: Сообщить переходы кнопок; отмена не создаёт щелчок.
        private function mouse(event:MouseEvent):void
        {
            trace("ROUTE-" + event.type);
        }

        // EN: Stage cancellation releases application-held pointer state.
        // RU: Отмена Stage снимает удерживаемое приложением состояние.
        private function cancel(event:Event):void
        {
            trace("ROUTE-CANCEL");
        }
    }
}
