// Copyright (c) 2026 bhgv
// EN: Observe a standalone dispatcher with a delegated event target.
// RU: Проверить отдельный диспетчер с переданной целью событий.
package demo
{
    import flash.display.MovieClip;
    import flash.display.Sprite;
    import flash.events.Event;
    import flash.events.EventDispatcher;

    public class DispatcherTargetMovie extends MovieClip
    {
        private var delegate:Sprite; // Identity published as the target of an event.
        private var dispatcher:EventDispatcher; // Object that owns the listener registrations.
        private var original:Event; // First dispatch uses this instance, subsequent calls can clone it.

        // EN: Dispatch a bubbling, cancelable event through the composed dispatcher.
        // RU: Отправить всплывающее отменяемое событие через составной диспетчер.
        public function DispatcherTargetMovie()
        {
            delegate = new Sprite();
            addChild(delegate);
            dispatcher = new EventDispatcher(delegate);
            addEventListener("probe", onAncestor);
            delegate.addEventListener("probe", onAncestor);
            addEventListener("parentOnly", onAncestor);
            delegate.addEventListener("delegateOnly", onAncestor);
            dispatcher.addEventListener("probe", onLocal);
            trace("listeners", dispatcher.hasEventListener("probe"), dispatcher.willTrigger("probe"),
                dispatcher.hasEventListener("parentOnly"), dispatcher.willTrigger("parentOnly"),
                dispatcher.willTrigger("delegateOnly"));
            original = new Event("probe", true, true);
            trace("first", dispatcher.dispatchEvent(original), original.target === delegate,
                original.currentTarget === delegate, original.isDefaultPrevented());
            trace("second", dispatcher.dispatchEvent(original), original.target === delegate,
                original.currentTarget === delegate, original.isDefaultPrevented());
        }

        // EN: Record target identity and whether dispatch cloned the source.
        // RU: Записать идентичность цели и признак копирования события.
        private function onLocal(event:Event):void
        {
            trace("local", event.target === delegate, event.currentTarget === delegate,
                event.currentTarget === dispatcher, event.eventPhase, event === original);
            event.preventDefault();
        }

        // EN: Distinguish the delegate's own listeners from its ancestor listeners.
        // RU: Различить слушателей переданного объекта и слушателей его родителя.
        private function onAncestor(event:Event):void
        {
            trace("display dispatch", event.target === delegate, event.currentTarget === this, event.eventPhase);
        }
    }
}
