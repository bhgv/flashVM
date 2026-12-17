/* Copyright (c) 2026 bhgv
 * EN: Observe confirmed Stage dimensions, immutable crop snapshots and trusted input transitions.
 * RU: Сверить подтверждённые размеры Stage, копии области и переходы по доверенному вводу.
 */
package demo
{
    import flash.display.Sprite;
    import flash.display.StageDisplayState;
    import flash.events.FullScreenEvent;
    import flash.events.MouseEvent;
    import flash.geom.Rectangle;

    [SWF(width="320", height="240", frameRate="18")]
    public final class Player9FullscreenMovie extends Sprite
    {
        public function Player9FullscreenMovie()
        {
            trace("display", stage.displayState, stage.fullScreenWidth, stage.fullScreenHeight,
                stage.fullScreenSourceRect === null, stage.stageWidth, stage.stageHeight);
            var crop:Rectangle = new Rectangle(30, 20, 280, 180);
            stage.fullScreenSourceRect = crop;
            crop.x = 0;
            var returned:Rectangle = stage.fullScreenSourceRect;
            returned.width = 4;
            trace("crop", stage.fullScreenSourceRect.x, stage.fullScreenSourceRect.y,
                stage.fullScreenSourceRect.width, stage.fullScreenSourceRect.height);
            try
            {
                stage.fullScreenSourceRect = new Rectangle(10, 10, 0, 100);
            }
            catch (badCrop:ArgumentError)
            {
                trace("bad crop", badCrop.errorID, stage.fullScreenSourceRect.width);
            }
            try
            {
                stage.displayState = "unsupported";
            }
            catch (badMode:ArgumentError)
            {
                trace("bad mode", badMode.errorID);
            }
            stage.addEventListener(FullScreenEvent.FULL_SCREEN, confirmed);
            stage.addEventListener(MouseEvent.MOUSE_UP, toggle);
            stage.dispatchEvent(new MouseEvent(MouseEvent.MOUSE_UP));
        }


        /* EN: Make one requested transition through the normal property setter.
         * RU: Запросить один переход через обычный сеттер свойства. */
        private function toggle(event:MouseEvent):void
        {
            try
            {
                stage.displayState = stage.displayState === StageDisplayState.NORMAL ?
                    StageDisplayState.FULL_SCREEN : StageDisplayState.NORMAL;
                trace("requested", stage.displayState);
            }
            catch (error:SecurityError)
            {
                trace("refused", error.errorID, stage.displayState);
            }
        }


        /* EN: Observe the native event and verify its handler cannot switch mode recursively.
         * RU: Сверить нативное событие и запрет рекурсивной смены режима из обработчика. */
        private function confirmed(event:FullScreenEvent):void
        {
            trace("confirmed", event.fullScreen, event.target === stage, event.currentTarget === stage,
                stage.displayState, stage.stageWidth, stage.stageHeight);
            if (event.fullScreen)
            {
                toggle(null);
                try
                {
                    stage.fullScreenSourceRect = null;
                }
                catch (busy:SecurityError)
                {
                    trace("crop locked", busy.errorID, stage.fullScreenSourceRect.width);
                }
            }
        }
    }
}
