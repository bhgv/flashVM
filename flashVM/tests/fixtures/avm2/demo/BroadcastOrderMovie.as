// Copyright (c) 2026 bhgv
// EN: Record frame broadcasts across reordering, detachment and resubscription.
// RU: Записать кадровые рассылки после смены порядка, отсоединения и повторной подписки.
package demo
{
    import flash.display.MovieClip;
    import flash.display.Sprite;
    import flash.events.Event;

    public class BroadcastOrderMovie extends MovieClip
    {
        private var first:Sprite = new Sprite();
        private var second:Sprite = new Sprite();
        private var outside:Sprite = new Sprite();
        private var late:Sprite = new Sprite();
        private var ticks:int;
        private var a:Function = log("enter first");
        private var b:Function = log("enter second");
        private var c:Function = log("enter outside");
        private var d:Function = log("enter late");


        // EN: Register two event types in different target orders.
        // RU: Зарегистрировать два типа событий в разном порядке целей.
        public function BroadcastOrderMovie()
        {
            addChild(first);
            addChild(second);
            second.addEventListener("enterFrame", b);
            stage.addEventListener("enterFrame", log("enter stage"));
            outside.addEventListener("enterFrame", c);
            first.addEventListener("enterFrame", a);
            addEventListener("enterFrame", enter);
            first.addEventListener("frameConstructed", log("built first"));
            second.addEventListener("frameConstructed", log("built second"));
            outside.addEventListener("frameConstructed", log("built outside"));
            stage.addEventListener("frameConstructed", log("built stage"));
            addEventListener("exitFrame", exit);
        }


        // EN: Retain a counted trace label for one subscribed receiver.
        // RU: Удержать метку трассы для подписанного получателя.
        private function log(label:String):Function
        {
            return function(event:Event):void
            {
                if (ticks <= 3)
                {
                    trace(label);
                }
            };
        }


        // EN: Change the display tree and resubscribe without changing listener identities.
        // RU: Изменить дерево сцены и подписаться снова теми же слушателями.
        private function enter(event:Event):void
        {
            ++ticks;
            trace("tick", ticks);
            if (ticks == 1)
            {
                late.addEventListener("enterFrame", d);
                second.removeEventListener("enterFrame", b);
                second.addEventListener("enterFrame", b);
                addChild(outside);
                setChildIndex(first, numChildren - 1);
            }
            if (ticks == 2)
            {
                first.removeEventListener("enterFrame", a);
                first.addEventListener("enterFrame", a);
                removeChild(second);
            }
        }


        // EN: Count complete ticks including the initial frame.
        // RU: Посчитать завершённые тики, включая первый кадр.
        private function exit(event:Event):void
        {
            if (ticks <= 3)
            {
                trace("end", ticks);
            }
            if (ticks == 3)
            {
                removeEventListener("enterFrame", enter);
                removeEventListener("exitFrame", exit);
                trace("done");
                ++ticks;
            }
        }
    }
}
