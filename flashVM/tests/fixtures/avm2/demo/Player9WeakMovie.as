// Copyright (c) 2026 bhgv
// EN: Verify weak closures after collection and enable the presentation outline.
// RU: Проверить слабые замыкания после сборки и включить границу области обновления.
package demo
{
    import flash.display.MovieClip;
    import flash.events.Event;
    import flash.profiler.showRedrawRegions;
    import flash.system.System;

    public class Player9WeakMovie extends MovieClip
    {
        private var receiver:WeakFixtureReceiver = new WeakFixtureReceiver("retained");

        // EN: Collect transient registrations and dispatch with the retained receiver.
        // RU: Собрать временные подписки и доставить событие удерживаемому получателю.
        public function Player9WeakMovie()
        {
            install();
            System.gc();
            dispatchEvent(new Event("probe"));
            removeEventListener("probe", receiver.handle);
            trace("weak-removed|" + hasEventListener("probe"));
            showRedrawRegions(true, 0x33aacc);
        }

        // EN: Register one live method, one transient method and a transient function.
        // RU: Зарегистрировать один живой и один временный метод, а также временную функцию.
        private function install():void
        {
            addEventListener("probe", receiver.handle, false, 0, true);
            addEventListener("probe", receiver.handle, false, 0, true);
            var transient:WeakFixtureReceiver = new WeakFixtureReceiver("discarded");
            addEventListener("probe", transient.handle, false, 0, true);
            addEventListener("probe", function(event:Event):void {
                trace("weak-function-discarded");
            }, false, 0, true);
        }
    }
}
