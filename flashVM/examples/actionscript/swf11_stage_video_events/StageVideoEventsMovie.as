// Copyright (c) 2026 bhgv
// EN: StageVideo event payloads and owner-published availability.
// RU: Данные событий StageVideo и доступность, публикуемая владельцем.
package
{
    import flash.display.MovieClip;
    import flash.events.Event;
    import flash.events.StageVideoAvailabilityEvent;
    import flash.events.StageVideoEvent;
    import flash.media.StageVideoAvailability;
    import flash.utils.getDefinitionByName;


    // EN: Run the example once and observe subsequent host presentations.
    // RU: Выполнить пример один раз и наблюдать дальнейшие выводы хоста.
    public final class StageVideoEventsMovie extends MovieClip
    {
        // EN: Construct explicit payloads, then subscribe to the Stage.
        // RU: Создать явные данные событий, затем подписаться на Stage.
        public function StageVideoEventsMovie()
        {
            super();
            stop();
            trace("constants", StageVideoAvailability.AVAILABLE, StageVideoAvailability.UNAVAILABLE,
                StageVideoAvailabilityEvent.STAGE_VIDEO_AVAILABILITY, StageVideoEvent.RENDER_STATE,
                StageVideoEvent.RENDER_STATUS_ACCELERATED, StageVideoEvent.RENDER_STATUS_SOFTWARE,
                StageVideoEvent.RENDER_STATUS_UNAVAILABLE);
            var emptyAvailability:StageVideoAvailabilityEvent =
                new StageVideoAvailabilityEvent(StageVideoAvailabilityEvent.STAGE_VIDEO_AVAILABILITY);
            var emptyRender:StageVideoEvent = new StageVideoEvent(StageVideoEvent.RENDER_STATE);
            trace("default", emptyAvailability.availability === null, emptyRender.status === null,
                emptyRender.colorSpace === null, emptyAvailability.bubbles, emptyRender.cancelable);
            var available:StageVideoAvailabilityEvent = new StageVideoAvailabilityEvent(
                StageVideoAvailabilityEvent.STAGE_VIDEO_AVAILABILITY, false, false,
                StageVideoAvailability.AVAILABLE);
            var software:StageVideoEvent = new StageVideoEvent(StageVideoEvent.RENDER_STATE,
                false, true, StageVideoEvent.RENDER_STATUS_SOFTWARE, "BT.709");
            trace("payload", available is Event, available.availability, software is Event,
                software.status, software.colorSpace, software.cancelable);
            trace("lookup", getDefinitionByName("flash.events::StageVideoAvailabilityEvent") === StageVideoAvailabilityEvent,
                getDefinitionByName("flash.events::StageVideoEvent") === StageVideoEvent,
                getDefinitionByName("flash.media::StageVideoAvailability") === StageVideoAvailability);
            addEventListener(StageVideoEvent.RENDER_STATE, onRenderState);
            trace("dispatch", dispatchEvent(software));
            stage.addEventListener(StageVideoAvailabilityEvent.STAGE_VIDEO_AVAILABILITY, onAvailability);
        }


        // EN: Read the typed event and cancel a synthetic render-state notification.
        // RU: Прочитать типизированное событие и отменить искусственное уведомление вывода.
        private function onRenderState(event:StageVideoEvent):void
        {
            trace("render", event.status, event.colorSpace, event.target === this);
            event.preventDefault();
        }


        // EN: Observe owner-render-boundary availability; no plane allocation here.
        // RU: Наблюдать доступность на границе вывода; не выделять плоскости здесь.
        private function onAvailability(event:StageVideoAvailabilityEvent):void
        {
            trace("host", event.availability, event.target === stage,
                event.currentTarget === stage, event.bubbles, event.cancelable);
        }
    }
}
