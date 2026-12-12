// Copyright (c) 2026 bhgv
// EN: Check Stage integration and the AS3 event propagation path.
// RU: Проверить подключение Stage и путь распространения событий AS3.
package demo
{
    import flash.display.DisplayObjectContainer;
    import flash.display.MovieClip;
    import flash.display.Shape;
    import flash.display.Sprite;
    import flash.display.Stage;
    import flash.events.Event;
    import flash.events.EventDispatcher;

    [SWF(width="128", height="64", frameRate="24")]
    public final class EventsMovie extends MovieClip
    {
        private var panel:Sprite;           // EN/RU: Former parent of the target / Прежний родитель цели.
        private var leaf:Shape;             // EN/RU: Mutable target / Перемещаемая цель.
        private var original:Event;         // EN/RU: Event sent twice / Повторно отправляемое событие.
        private var local:EventDispatcher; // EN/RU: Independent recipient / Независимый получатель.


        // EN: Build a display path, remove its target mid-dispatch, then send the event again.
        // RU: Построить путь, отсоединить цель при доставке и отправить событие повторно.
        public function EventsMovie()
        {
            stop();
            var active:Stage = stage;
            trace("stage", active === stage, active === parent, active is DisplayObjectContainer,
                root === this, active.stage === active, active.stageWidth, active.stageHeight, active.frameRate);
            var stageChild:Function = active.getChildAt;
            trace("stageChild", stageChild(0) === this, active.getChildByName(name) === this,
                active.getChildIndex(this), active.contains(this));
            active.scaleMode = "noScale";
            trace("viewport", active.scaleMode, active.stageWidth, active.stageHeight, active.numChildren);
            active.addEventListener(Event.RESIZE, resized);
            active.addEventListener(Event.ENTER_FRAME, frameTick);
            active.addEventListener("probe", captureStage, true);
            active.addEventListener("probe", bubbleStage);
            active.addEventListener("ancestorOnly", skipped);

            panel = new Sprite();
            leaf = new Shape();
            trace("detached", panel.stage === null, panel.root === null);
            addChild(panel);
            panel.addChild(leaf);
            panel.addEventListener("probe", capturePanel, true);
            panel.addEventListener("probe", bubblePanel);
            leaf.addEventListener("probe", skipped, true);
            leaf.addEventListener("probe", targetLeaf);
            leaf.addEventListener("probe", targetLeaf);
            trace("attached", leaf.stage === active, leaf.root === this, leaf.willTrigger("ancestorOnly"));
            original = new Event("probe", true, true);
            trace("result", leaf.dispatchEvent(original), original.target === leaf,
                original.currentTarget === null, original.isDefaultPrevented(), leaf.willTrigger("ancestorOnly"));

            local = new EventDispatcher();
            local.addEventListener("probe", cloned);
            var send:Function = local.dispatchEvent;
            trace("redispatch", send(original), original.target === leaf);

            panel.addEventListener("halt", skipped);
            panel.addEventListener("halt", halt, false, 8);
            active.addEventListener("halt", skipped);
            panel.dispatchEvent(new Event("halt", true));
        }


        // EN: Verify ancestor identity in the capture phase.
        // RU: Проверить идентификатор предка в фазе захвата.
        private function captureStage(event:Event):void
        {
            trace("captureStage", event.type, event.eventPhase, event.currentTarget === stage, event.target === leaf);
        }


        // EN: Verify order of capture from outside to inside.
        // RU: Проверить порядок захвата снаружи внутрь.
        private function capturePanel(event:Event):void
        {
            trace("capturePanel", event.eventPhase, event.currentTarget === panel);
        }


        // EN: Prevent the default and mutate the tree without changing the saved path.
        // RU: Отменить действие и изменить дерево, сохраняя исходный путь.
        private function targetLeaf(event:Event):void
        {
            trace("target", event.eventPhase, event.currentTarget === leaf, event.bubbles, event.cancelable);
            event.preventDefault();
            panel.removeChild(leaf);
        }


        // EN: Verify the old parent remains on the current dispatch path.
        // RU: Проверить, что прежний родитель остался в текущем пути доставки.
        private function bubblePanel(event:Event):void
        {
            trace("bubblePanel", event.eventPhase, event.currentTarget === panel, leaf.parent === null);
        }


        // EN: Observe the default-action flag at the outermost receiver.
        // RU: Проверить флаг действия по умолчанию у внешнего получателя.
        private function bubbleStage(event:Event):void
        {
            trace("bubbleStage", event.eventPhase, event.isDefaultPrevented());
        }


        // EN: The second dispatch uses a new event and preserves the original target.
        // RU: При повторной доставке используется копия, цель оригинала сохраняется.
        private function cloned(event:Event):void
        {
            trace("clone", event !== original, event.target === local, event.eventPhase, event.isDefaultPrevented());
        }


        // EN: Stop the remaining callbacks on this target and its ancestors.
        // RU: Пропустить остальные обработчики на цели и предках.
        private function halt(event:Event):void
        {
            trace("halt", event.eventPhase);
            event.stopImmediatePropagation();
        }


        // EN: Read the new host viewport from the same Stage after resizing.
        // RU: Прочитать новый размер области из того же Stage после изменения.
        private function resized(event:Event):void
        {
            trace("resize", event.target === stage, event.eventPhase, stage.stageWidth, stage.stageHeight);
        }


        // EN: Stage receives the canonical movie's native frame tick.
        // RU: Stage получает нативный кадровый тик основного фильма.
        private function frameTick(event:Event):void
        {
            trace("stageFrame", event.target === stage, event.eventPhase);
            stage.removeEventListener(Event.ENTER_FRAME, frameTick);
        }


        // EN: Any call to this listener means the phase routing failed.
        // RU: Вызов этого слушателя означает ошибку маршрутизации фаз.
        private function skipped(event:Event):void
        {
            trace("unexpected", event.type, event.eventPhase);
        }
    }
}
