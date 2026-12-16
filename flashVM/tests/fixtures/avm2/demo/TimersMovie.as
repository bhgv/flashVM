/* Copyright (c) 2026 bhgv
 * EN: Drive typed Timer events, function scheduling and rearming during a poll.
 * RU: Проверить события Timer, отложенные функции и перепланирование из обработчика.
 */
package demo
{
    import flash.display.MovieClip;
    import flash.events.EventDispatcher;
    import flash.events.TimerEvent;
    import flash.utils.Timer;
    import flash.utils.clearInterval;
    import flash.utils.clearTimeout;
    import flash.utils.getTimer;
    import flash.utils.setInterval;
    import flash.utils.setTimeout;

    public class TimersMovie extends MovieClip
    {
        private var repeating:Timer; /* The finite timer driven by the host. */
        private var deferred:Timer;  /* Rescheduled from the first listener. */
        private var interval:uint;  /* ID consumed by its own callback. */

        /* EN: Prepare timeouts and timers without delivering a callback inline.
         * RU: Подготовить таймеры без синхронного вызова обработчиков. */
        public function TimersMovie()
        {
            var authored:TimerEvent = new TimerEvent("custom", true, true);
            authored.preventDefault();
            var copy:TimerEvent = authored.clone() as TimerEvent;
            trace("authored|" + (copy !== authored && copy.target === null && copy.currentTarget === null &&
                !copy.isDefaultPrevented() && authored.isDefaultPrevented()) + "|" + copy.toString());
            var clock:Function = getTimer;
            trace("clock|" + (clock.length === 0 && clock() >= 0));
            try
            {
                new Timer(-1);
            }
            catch (e:Error)
            {
                trace("delay|" + e.errorID);
            }
            repeating = new Timer(60000, 3);
            repeating.repeatCount = 2;
            deferred = new Timer(0);
            repeating.addEventListener(TimerEvent.TIMER, tick);
            repeating.addEventListener(TimerEvent.TIMER_COMPLETE, complete);
            deferred.addEventListener(TimerEvent.TIMER, unexpected);
            trace("dispatch|" + (repeating is EventDispatcher) + "|" + repeating.running + "|" +
                repeating.currentCount + "|" + repeating.repeatCount + "|" + repeating.delay);
            var start:Function = repeating.start;
            start();
            repeating.start();
            repeating.delay = 0.5;
            deferred.start();
            var schedule:Function = setTimeout;
            schedule(once, 0, "data", 42);
            clearTimeout(setTimeout(unexpected, 0));
            interval = setInterval(tickInterval, 0, 7);
        }

        /* EN: Defer a pending second timer from the current poll batch.
         * RU: Отложить второй таймер, ожидающий в текущей порции опроса. */
        private function tick(e:TimerEvent):void
        {
            trace("tick|" + repeating.currentCount + "|" + (e.target === repeating) + "|" + e.eventPhase);
            e.updateAfterEvent();
            if (repeating.currentCount === 1)
            {
                var clone:Function = e.clone;
                var copy:TimerEvent = clone() as TimerEvent;
                trace("clone|" + (copy !== e && copy.target === null && copy.currentTarget === null) +
                    "|" + copy.toString());
                deferred.delay = 60000;
            }
            else
            {
                deferred.stop();
            }
        }

        /* EN: Verify that completion stops the timer while preserving its count.
         * RU: Проверить остановку таймера с сохранением счётчика при завершении. */
        private function complete(e:TimerEvent):void
        {
            repeating.start();
            trace("complete|" + repeating.currentCount + "|" + repeating.running + "|" + e.type);
            repeating.reset();
            trace("reset|" + repeating.currentCount);
        }

        /* EN: Read copied arguments on a one-shot call. / RU: Прочитать копии аргументов разового вызова. */
        private function once(word:String, value:int):void
        {
            trace("timeout|" + word + "|" + value);
        }

        /* EN: Cancel the active interval by its published ID. / RU: Снять интервал по его ID. */
        private function tickInterval(value:int):void
        {
            clearInterval(interval);
            trace("interval|" + value);
        }

        /* EN: Report an unexpected delivery. / RU: Сообщить о неожиданной доставке. */
        private function unexpected(...args):void
        {
            trace("unexpected|" + args.length);
        }
    }
}
