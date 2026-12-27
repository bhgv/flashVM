// Copyright (c) 2026 bhgv
// EN: Stage-owned handles, copied viewport, attachment and retirement.
// RU: Объекты Stage, копия viewport, привязка и завершение.
package
{
    import flash.display.MovieClip;
    import flash.errors.IllegalOperationError;
    import flash.events.Event;
    import flash.events.EventDispatcher;
    import flash.events.StageVideoAvailabilityEvent;
    import flash.events.StageVideoEvent;
    import flash.geom.Rectangle;
    import flash.media.StageVideo;
    import flash.net.NetConnection;
    import flash.net.NetStream;
    import flash.utils.getDefinitionByName;


    // EN: Observe distinct owner presentation boundaries selected by the native test.
    // RU: Наблюдать отдельные границы вывода владельца, заданные нативным тестом.
    public final class StageVideoObjectsMovie extends MovieClip
    {
        private var first:*; // EN: Original plane zero. RU: Исходная плоскость 0.
        private var second:*; // EN: Original plane one. RU: Исходная плоскость 1.
        private var replacement:*; // EN: New plane one after shrink. RU: Новая плоскость 1 после уменьшения.
        private var retained:Vector.<StageVideo>; // EN: Original snapshot. RU: Исходный снимок.
        private var stream:NetStream; // EN: Retain across host detach. RU: Удержать после отвязки хостом.
        private var phase:int; // EN: Owner render count. RU: Число выводов.


        // EN: Read two configured planes and set up one detached stream.
        // RU: Прочитать две настроенные плоскости и подготовить один поток.
        public function StageVideoObjectsMovie()
        {
            super();
            stop();
            retained = stage.stageVideos;
            first = retained[0];
            second = retained[1];
            trace("list", retained.length, retained.fixed, first is StageVideo,
                first is EventDispatcher, first === stage.stageVideos[0],
                first !== second, getDefinitionByName("flash.media::StageVideo") === StageVideo);
            var view:Rectangle = new Rectangle(3, 4, 50, 40);
            first.viewPort = view;
            first.depth = -3;
            view.x = 999;
            var copy:Rectangle = first.viewPort;
            copy.width = 1;
            var rejected:Boolean = false;
            var readonly:Boolean = false;
            try
            {
                first.viewPort = new Rectangle(3, 4, -1, 50);
            }
            catch (error:ArgumentError)
            {
                rejected = true;
            }
            try
            {
                first.videoWidth = 100;
            }
            catch (error2:ReferenceError)
            {
                readonly = true;
            }
            var actual:Rectangle = first.viewPort;
            trace("view", actual.x, actual.y, actual.width, actual.height, first.depth,
                first.videoWidth, first.videoHeight, rejected, readonly);
            var connection:NetConnection = new NetConnection();
            connection.connect(null);
            stream = new NetStream(connection);
            stream.bufferTime = 0.1;
            first.attachNetStream(stream);
            stream.play("clip.flv");
            retained[0] = null;
            trace("independent", retained[0] === null, stage.stageVideos[0] === first);
            // EN: The original plane remains owned by Stage even after editing the copy.
            // RU: После изменения копии исходная плоскость остаётся у Stage.
            first.addEventListener(StageVideoEvent.RENDER_STATE, onState);
            second.addEventListener(StageVideoEvent.RENDER_STATE, onState);
            stage.addEventListener(StageVideoAvailabilityEvent.STAGE_VIDEO_AVAILABILITY, onAvailability);
            addEventListener(Event.RENDER, onRender);
            // EN: Wait for a software frame before starting the render-phase exercise.
            // RU: Дождаться программного кадра до проверки фаз render.
        }


        // EN: Verify typed state, target and truthful unknown color metadata.
        // RU: Проверить тип события, получателя и неизвестные цветовые метаданные.
        private function onState(event:StageVideoEvent):void
        {
            var name:String = event.target === first ? "first" :
                event.target === second ? "second" : "replacement";
            trace("state", name, event.status, event.colorSpace === null,
                event.target === event.currentTarget, event.bubbles, event.cancelable);
            if (phase === 0 && event.target === first && event.status === StageVideoEvent.RENDER_STATUS_SOFTWARE)
            {
                stage.invalidate();
            }
        }


        // EN: Only pool removal wakes the third ordinary render phase.
        // RU: Только удаление пула запускает третью обычную фазу render.
        private function onAvailability(event:StageVideoAvailabilityEvent):void
        {
            if (phase === 2 && event.availability === "unavailable")
            {
                stage.invalidate();
            }
        }


        // EN: Return true when a stale handle cannot expose native placement.
        // RU: Вернуть true, если устаревший объект не может читать размещение.
        private function stale(handle:*):Boolean
        {
            try
            {
                var value:Rectangle = handle.viewPort;
            }
            catch (error:IllegalOperationError)
            {
                try
                {
                    handle.attachNetStream(null);
                }
                catch (attachment:IllegalOperationError)
                {
                    return true;
                }
            }
            return false;
        }


        // EN: Compare each current pool with retained handles across shrink/growth.
        // RU: Сравнить пул с сохранёнными объектами после уменьшения/роста.
        private function onRender(event:Event):void
        {
            ++phase;
            var planes:Vector.<StageVideo> = stage.stageVideos;
            if (phase === 1)
            {
                trace("shrink", planes.length, planes[0] === first, stale(second), retained.length,
                    first.videoWidth, first.videoHeight);
            }
            else if (phase === 2)
            {
                replacement = planes[1];
                replacement.addEventListener(StageVideoEvent.RENDER_STATE, onState);
                trace("grow", planes.length, planes[0] === first, replacement !== second, stale(second));
                first.attachNetStream(null);
                return; // EN: Observe the detach before zero planes. RU: Наблюдать отвязку до нуля.
            }
            else if (phase === 3)
            {
                trace("zero", planes.length, stale(first), stale(replacement));
            }
            else if (phase === 4)
            {
                trace("again", planes.length, planes[0] !== first, stale(first));
                return;
            }
            stage.invalidate();
        }
    }
}
