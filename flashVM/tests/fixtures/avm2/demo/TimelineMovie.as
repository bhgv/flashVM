// Copyright (c) 2026 bhgv
// EN: Exercise MovieClip frame navigation and target-phase listeners in SWF 9.
// RU: Проверить переходы кадров MovieClip и слушателей фазы цели в SWF 9.
package demo
{
    import flash.display.MovieClip;
    import flash.display.Shape;
    import flash.display.Sprite;
    import flash.events.Event;
    import flash.events.EventPhase;
    import flash.utils.getDefinitionByName;

    public final class TimelineMovie extends MovieClip
    {
        private var ticks:int;       // EN/RU: Delivered display ticks / Доставленные тики.
        private var revisited:Boolean; // EN/RU: Frame two ran before / Второй кадр уже исполнен.
        private var resumed:Boolean;   // EN/RU: Normal playback resumed / Проигрывание возобновлено.
        private var shape:Shape;       // EN/RU: Attached leaf / Присоединённая фигура.
        private var offstage:Sprite;   // EN/RU: Detached, retained subscriber / Удерживаемый получатель вне сцены.
        private var liveCallback:Function; // EN/RU: Sole strong reference to a weak listener / Сильная ссылка слабой подписки.


        // EN: Stop the playhead, install callbacks and check a rejected registration.
        // RU: Остановить кадр, установить обработчики и проверить отклонение регистрации.
        public function TimelineMovie()
        {
            stop();
            var eventName:String = Event.ENTER_FRAME;
            addEventListener(eventName, tick);
            addEventListener(eventName, tick);
            addEventListener(eventName, once, false, 5);
            addEventListener("frameConstructed", phase);
            addEventListener("exitFrame", phase);
            addFrameScript(0, first, 1, second, 2, third);
            try
            {
                addFrameScript(0, third, 3, first);
            }
            catch (error:ArgumentError)
            {
                trace("rejected", error.errorID);
            }
            subscribeOffstage(eventName);
            shape = new Shape();
            shape.addEventListener(eventName, onceOnShape);
            addChild(shape);
            trace("init", currentFrame, totalFrames, currentLabel, hasEventListener(eventName));
        }


        // EN: Keep one offstage receiver and one weak callback. The other receiver and
        // weak callback lose their last strong references when the constructor returns.
        // RU: Удержать одного получателя вне сцены и один слабый обработчик. Второй
        // получатель и обработчик теряют последние сильные ссылки после конструктора.
        private function subscribeOffstage(eventName:String):void
        {
            var phases:Class = getDefinitionByName("flash.events::EventPhase") as Class;
            trace("phase", phases === EventPhase, phases["CAPTURING_PHASE"], phases["BUBBLING_PHASE"]);
            offstage = new Sprite();
            offstage.addEventListener(eventName, detached);
            offstage.addEventListener("frameConstructed", detached);
            offstage.addEventListener("exitFrame", detached);
            liveCallback = function(event:Event):void
            {
                trace("weak live", event.target === offstage);
                liveCallback = null;
            };
            offstage.addEventListener(eventName, liveCallback, false, 0, true);
            offstage.addEventListener(eventName, function(event:Event):void
            {
                trace("unreachable listener");
            }, false, 0, true);
            subscribeUnreachable(eventName);
        }


        // EN: Create a receiver in a scope that no closure captures.
        // RU: Создать получателя в области, которую не захватывает замыкание.
        private function subscribeUnreachable(eventName:String):void
        {
            var abandoned:Sprite = new Sprite();
            abandoned.addEventListener(eventName, unreachable);
        }


        // EN: Verify both initial broadcasts and remove each completed subscription.
        // RU: Проверить оба начальных события и снять каждую сработавшую подписку.
        private function phase(event:Event):void
        {
            trace(event.type, event.target === this, event.currentTarget === this,
                event.eventPhase, event.bubbles, event.cancelable);
            removeEventListener(event.type, phase);
        }


        // EN: Run once at higher priority and remove this subscription.
        // RU: Сработать один раз с повышенным приоритетом и снять подписку.
        private function once(event:Event):void
        {
            trace("once", event.type, event.target === this, event.currentTarget === this,
                event.eventPhase, event.bubbles, event.cancelable);
            var remove:Function = removeEventListener;
            remove(Event.ENTER_FRAME, once);
        }


        // EN: Count owning ticks, seek by label on tick two, then unsubscribe.
        // RU: Считать тики владельца, перейти по метке на втором тике, затем отписаться.
        private function tick(event:Event):void
        {
            ++ticks;
            trace("tick", ticks, currentFrame, currentLabel);
            if (ticks == 2)
            {
                var seek:Function = gotoAndStop;
                seek("middle", null);
            }
            if (ticks == 4)
            {
                removeEventListener(Event.ENTER_FRAME, tick);
                trace("removed", !hasEventListener(Event.ENTER_FRAME));
            }
        }


        // EN: Observe registration rollback and reject a missing frame label.
        // RU: Проверить прежнюю регистрацию и отклонить отсутствующую метку.
        private function first():void
        {
            trace("script", 1);
            if (resumed)
            {
                stop();
                trace("wrapped", currentFrame);
                return;
            }
            try
            {
                gotoAndPlay("absent");
            }
            catch (error:ArgumentError)
            {
                trace("missing", error.errorID, currentFrame);
            }
        }


        // EN: Test a manual step on entry and resume playing on return.
        // RU: Проверить переход на первом входе и проигрывание при возврате.
        private function second():void
        {
            trace("script", 2);
            if (!revisited)
            {
                revisited = true;
                nextFrame();
                trace("deferred", currentFrame);
            }
            else
            {
                resumed = true;
                addFrameScript(2, null);
                gotoAndPlay(3);
            }
        }


        // EN: Return to frame two with a stopped playhead.
        // RU: Вернуться на второй кадр с остановленным проигрыванием.
        private function third():void
        {
            trace("script", 3);
            prevFrame();
        }


        // EN: Verify that an attached leaf ticks even without frame scripts.
        // RU: Проверить тик присоединённой фигуры без кадровых скриптов.
        private function onceOnShape(event:Event):void
        {
            trace("shape", event.target === shape, event.currentTarget === shape);
            shape.removeEventListener(Event.ENTER_FRAME, onceOnShape);
        }


        // EN: Observe a direct broadcast outside the tree, then join the active scene.
        // RU: Проверить прямую рассылку вне дерева, затем присоединиться к сцене.
        private function detached(event:Event):void
        {
            trace("detached", event.type, event.target === offstage,
                event.currentTarget === offstage, event.eventPhase == EventPhase.AT_TARGET);
            offstage.removeEventListener(event.type, detached);
            if (event.type == Event.ENTER_FRAME)
            {
                addChild(offstage);
            }
        }


        // EN: Report an unexpected delivery to a collected receiver.
        // RU: Записать ошибочную доставку освобождённому получателю.
        private function unreachable(event:Event):void
        {
            trace("unreachable receiver", event.type);
        }
    }
}
