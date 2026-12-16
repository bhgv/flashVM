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
    import flash.events.FocusEvent;
    import flash.events.KeyboardEvent;
    import flash.events.MouseEvent;
    import flash.events.ProgressEvent;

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

            inspectInputEvents();
            inspectProgress();
            var custom:Event = new Event("custom", true);
            var format:Function = custom.formatToString;
            trace("customString", format("Probe", "bubbles", "type", "eventPhase"));
            trace("emptyFormat", format.length, format("Empty"));

            local = new EventDispatcher();
            local.addEventListener("probe", cloned);
            var send:Function = local.dispatchEvent;
            trace("redispatch", send(original), original.target === leaf);
            var clean:Event = original.clone();
            trace("baseClone", clean !== original, clean.type, clean.bubbles, clean.cancelable,
                clean.target === null, clean.currentTarget === null, clean.isDefaultPrevented());

            panel.addEventListener("halt", skipped);
            panel.addEventListener("halt", halt, false, 8);
            active.addEventListener("halt", skipped);
            panel.dispatchEvent(new Event("halt", true));
            panel.addEventListener("haltAfterTarget", haltAfterTarget, false, 8);
            panel.addEventListener("haltAfterTarget", haltSibling);
            active.addEventListener("haltAfterTarget", skipped);
            panel.dispatchEvent(new Event("haltAfterTarget", true));
        }


        // EN: Check a default socket event and an independently modifiable progress copy.
        // RU: Проверить событие сокета по умолчанию и независимую копию события прогресса.
        private function inspectProgress():void
        {
            var socketData:ProgressEvent = new ProgressEvent(ProgressEvent.SOCKET_DATA);
            trace("socketProgress", socketData.type, socketData.bytesLoaded, socketData.bytesTotal);
            var progress:ProgressEvent = new ProgressEvent(ProgressEvent.PROGRESS, false, true, 224, 1024);
            var copy:ProgressEvent = progress.clone() as ProgressEvent;
            copy.bytesLoaded = 512;
            copy.bytesTotal = 2048;
            trace("progressCopy", copy !== progress, progress.bytesLoaded, progress.bytesTotal, copy.toString());
        }


        // EN: Check complete copies of constructed input events and derived pointer coordinates.
        // RU: Проверить полные копии созданных событий ввода и производные координаты указателя.
        private function inspectInputEvents():void
        {
            var keyboard:KeyboardEvent = new KeyboardEvent(KeyboardEvent.KEY_DOWN, true, false,
                65, 66, 1, true, false, true);
            var formatKey:Function = keyboard.toString;
            trace("keyString", formatKey());
            var keyCopy:KeyboardEvent = keyboard.clone() as KeyboardEvent;
            keyCopy.charCode = 90;
            keyCopy.keyCode = 91;
            keyCopy.keyLocation = 2;
            keyCopy.ctrlKey = false;
            keyCopy.altKey = true;
            keyCopy.shiftKey = false;
            trace("keyClone", keyCopy !== keyboard, keyboard.charCode, keyCopy.charCode, keyCopy.keyCode,
                keyCopy.keyLocation, keyCopy.ctrlKey, keyCopy.altKey, keyCopy.shiftKey);

            var mouse:MouseEvent = new MouseEvent(MouseEvent.MOUSE_DOWN, true, false, 8, 11,
                null, false, true, false, true, -2);
            trace("mouseString", mouse.toString());
            var mouseCopy:MouseEvent = mouse.clone() as MouseEvent;
            mouseCopy.localX = 3;
            mouseCopy.localY = 4;
            mouseCopy.delta = 2;
            mouseCopy.buttonDown = false;
            mouseCopy.ctrlKey = true;
            mouseCopy.altKey = false;
            mouseCopy.shiftKey = true;
            panel.x = 17;
            panel.y = 31;
            panel.dispatchEvent(mouseCopy);
            trace("mouseClone", mouseCopy !== mouse, mouse.localX, mouseCopy.localX, mouseCopy.localY,
                mouseCopy.stageX, mouseCopy.stageY, mouseCopy.delta, mouseCopy.buttonDown, mouseCopy.ctrlKey,
                mouseCopy.altKey, mouseCopy.shiftKey, mouseCopy.relatedObject === null);

            var focus:FocusEvent = new FocusEvent(FocusEvent.KEY_FOCUS_CHANGE, true, false, panel, true, 9);
            var focusCopy:FocusEvent = focus.clone() as FocusEvent;
            trace("focusClone", focusCopy !== focus, focusCopy.relatedObject === panel, focusCopy.shiftKey, focusCopy.keyCode);
            focusCopy.relatedObject = null;
            focusCopy.shiftKey = false;
            focusCopy.keyCode = 4;
            trace("focusFields", focus.relatedObject === panel, focusCopy.relatedObject === null,
                focusCopy.shiftKey, focusCopy.keyCode);
        }


        // EN: Verify ancestor identity in the capture phase.
        // RU: Проверить идентификатор предка в фазе захвата.
        private function captureStage(event:Event):void
        {
            trace("captureStage", event.type, event.eventPhase, event.currentTarget === stage, event.target === leaf);
            trace("eventString", event.toString());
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


        // EN: Stop ancestor delivery but leave the remaining callback on this target active.
        // RU: Остановить доставку предкам, сохранив следующий обработчик самой цели.
        private function haltAfterTarget(event:Event):void
        {
            trace("haltAfterTarget", event.eventPhase);
            event.stopPropagation();
        }


        // EN: Verify that the second target callback can still run after stopPropagation.
        // RU: Убедиться, что после stopPropagation второй обработчик цели выполняется.
        private function haltSibling(event:Event):void
        {
            trace("haltSibling", event.currentTarget === panel);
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
