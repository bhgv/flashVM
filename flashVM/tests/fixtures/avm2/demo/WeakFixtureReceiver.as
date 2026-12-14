// Copyright (c) 2026 bhgv
// EN: A receiver whose method observes its own retained state.
// RU: Получатель, метод которого читает собственное сохранённое состояние.
package demo
{
    import flash.events.Event;

    public class WeakFixtureReceiver
    {
        private var label:String;

        // EN: Retain the supplied label. / RU: Сохранить переданную метку.
        public function WeakFixtureReceiver(name:String)
        {
            label = name;
        }

        // EN: Report dispatch to this receiver. / RU: Сообщить о доставке этому получателю.
        public function handle(event:Event):void
        {
            trace("weak-method|" + label + "|" + event.type);
        }
    }
}
