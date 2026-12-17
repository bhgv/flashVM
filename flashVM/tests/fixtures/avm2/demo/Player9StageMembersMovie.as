// Copyright (c) 2026 bhgv
// EN: Verify Stage bounds, display-list edits, event dispatch and restricted writes in SWF 9.
// RU: Проверить размеры Stage, правки списка сцены, события и ограничения записи в SWF 9.
package demo
{
    import flash.display.Sprite;
    import flash.display.Stage;
    import flash.display.StageAlign;
    import flash.display.StageQuality;
    import flash.display.StageScaleMode;
    import flash.errors.IllegalOperationError;
    import flash.events.Event;


    // EN: Use a fixed published viewport and measure the drawn objects separately.
    // RU: Использовать заданную область показа и отдельно измерить нарисованные объекты.
    [SWF(width="320", height="240", frameRate="18")]
    public final class Player9StageMembersMovie extends Sprite
    {
        // EN: Trace the initial Stage and exercise its public API through the live document.
        // RU: Записать начальное состояние Stage и проверить API на работающем документе.
        public function Player9StageMembersMovie()
        {
            var screen:Stage = stage;
            trace("stage", screen.root === screen, screen.parent === null, screen.stage === screen,
                screen.alpha, screen.rotation, screen.scaleX, screen.scaleY, screen.visible);
            policy(screen);
            children(screen);
            events(screen);
            restrictions(screen);
        }


        // EN: Write mutable viewport and input options, then observe their reflected values.
        // RU: Записать изменяемые параметры показа и ввода, затем проверить их чтение.
        private function policy(screen:Stage):void
        {
            trace("viewport", screen.stageWidth, screen.stageHeight, screen.frameRate);
            screen.scaleMode = StageScaleMode.NO_SCALE;
            var w:int = screen.stageWidth;
            var h:int = screen.stageHeight;
            screen.stageWidth = w + 23;
            screen.stageHeight = h + 47;
            trace("host dimensions", screen.stageWidth === w, screen.stageHeight === h);
            screen.align = StageAlign.BOTTOM_RIGHT;
            screen.scaleMode = StageScaleMode.EXACT_FIT;
            screen.quality = StageQuality.LOW;
            screen.showDefaultContextMenu = false;
            trace("policy", screen.align === StageAlign.BOTTOM_RIGHT, screen.scaleMode === StageScaleMode.EXACT_FIT,
                screen.quality === "LOW", screen.showDefaultContextMenu);
            trace("input default", screen.mouseChildren, screen.mouseEnabled, screen.tabChildren);
            screen.mouseChildren = false;
            trace("input disabled", screen.mouseChildren, screen.mouseEnabled);
            screen.mouseChildren = true;
            trace("input restored", screen.mouseChildren);
        }


        // EN: Edit Stage siblings and compare their visual bounds with the stable viewport.
        // RU: Изменить порядок детей Stage и сравнить границы сцены с размером области показа.
        private function children(screen:Stage):void
        {
            var left:Sprite = new Sprite();
            left.graphics.beginFill(0x102030);
            left.graphics.drawRect(10, 20, 40, 10);
            left.graphics.endFill();
            var right:Sprite = new Sprite();
            right.graphics.beginFill(0x304050);
            right.graphics.drawRect(70, 25, 20, 15);
            right.graphics.endFill();
            trace("initial children", screen.numChildren, screen.getChildAt(0) === this, screen.width, screen.height);
            trace("add", screen.addChild(left) === left, screen.addChildAt(right, 1) === right, screen.numChildren);
            trace("bounds", screen.width, screen.height, screen.stageWidth, screen.stageHeight);
            screen.swapChildrenAt(1, 2);
            trace("swap", screen.getChildAt(1) === left, screen.getChildAt(2) === right);
            screen.setChildIndex(right, 0);
            trace("move", screen.getChildAt(0) === right, screen.getChildAt(1) === this);
            trace("remove", screen.removeChildAt(0) === right, right.parent === null, screen.numChildren,
                screen.width, screen.height);
        }


        // EN: Exercise the dispatcher through Stage, with cancellation and listener removal.
        // RU: Проверить диспетчер Stage, отмену события и удаление обработчика.
        private function events(screen:Stage):void
        {
            var listener:Function = function(event:Event):void
            {
                trace("listener", event.target === screen, event.currentTarget === screen, event.eventPhase);
                event.preventDefault();
            };
            screen.addEventListener("stageProbe", listener);
            trace("registered", screen.hasEventListener("stageProbe"), screen.willTrigger("stageProbe"));
            trace("dispatch", screen.dispatchEvent(new Event("stageProbe", false, true)));
            screen.removeEventListener("stageProbe", listener);
            trace("removed", screen.hasEventListener("stageProbe"), screen.willTrigger("stageProbe"));
        }


        // EN: Require error 2071 for each Stage override and for the text snapshot getter.
        // RU: Проверить ошибку 2071 для каждого переопределённого сеттера и чтения textSnapshot.
        private function restrictions(screen:Stage):void
        {
            var names:Array = [
                "accessibilityImplementation", "accessibilityProperties", "alpha", "blendMode", "cacheAsBitmap",
                "contextMenu", "filters", "focusRect", "height", "mask", "mouseEnabled", "name", "opaqueBackground",
                "rotation", "scale9Grid", "scaleX", "scaleY", "scrollRect", "tabEnabled", "tabIndex", "transform",
                "visible", "width", "x", "y"
            ];
            for each (var name:String in names)
            {
                try
                {
                    screen[name] = null;
                    throw new Error("Stage accepted " + name);
                }
                catch (error:IllegalOperationError)
                {
                    if (error.errorID !== 2071)
                    {
                        throw error;
                    }
                }
            }
            trace("restricted setters", names.length);
            try
            {
                trace(screen.textSnapshot);
                throw new Error("Stage returned a TextSnapshot");
            }
            catch (snapshotError:IllegalOperationError)
            {
                trace("restricted snapshot", snapshotError.errorID);
            }
        }
    }
}
