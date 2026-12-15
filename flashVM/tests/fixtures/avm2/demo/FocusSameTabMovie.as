/* Copyright (c) 2026 bhgv
 * EN: Observe a Tab preview when the current focus is the sole candidate.
 * RU: Проверить предварительное событие Tab для единственного получателя фокуса.
 */
package demo
{
    import flash.display.Sprite;
    import flash.events.FocusEvent;

    public class FocusSameTabMovie extends Sprite
    {
        private var candidate:Sprite = new Sprite(); // Participates in Tab traversal.
        private var alternate:Sprite = new Sprite(); // Can receive scripted focus.


        /* EN: Prepare one Tab candidate and listen on the child and Stage.
         * RU: Подготовить единственную цель Tab и подписки на потомке и Stage. */
        public function FocusSameTabMovie()
        {
            candidate.tabEnabled = true;
            addChild(candidate);
            addChild(alternate);
            candidate.addEventListener(FocusEvent.KEY_FOCUS_CHANGE, previewCandidate);
            stage.addEventListener(FocusEvent.KEY_FOCUS_CHANGE, previewStage);
            stage.addEventListener(FocusEvent.FOCUS_IN, changed);
            stage.addEventListener(FocusEvent.FOCUS_OUT, changed);
        }


        /* EN: Cancel forward Tab on the candidate and redirect reverse Tab.
         * RU: Отменить прямой Tab на цели и перенаправить обратный Tab. */
        private function previewCandidate(event:FocusEvent):void
        {
            trace("target", event.eventPhase, event.target === candidate, event.relatedObject === candidate,
                event.keyCode, event.shiftKey, event.cancelable);
            if (event.shiftKey)
            {
                stage.focus = alternate;
            }
            else
            {
                event.preventDefault();
            }
        }


        /* EN: Observe the preview after target listeners and any nested focus update.
         * RU: Проверить предварительное событие после обработчиков цели и вложенной смены фокуса. */
        private function previewStage(event:FocusEvent):void
        {
            trace("stage", event.eventPhase, event.target === stage, event.relatedObject === candidate,
                event.isDefaultPrevented(), label(stage.focus));
        }


        /* EN: Report only actual focus changes with their published endpoint.
         * RU: Записать только фактические смены фокуса и опубликованного получателя. */
        private function changed(event:FocusEvent):void
        {
            trace(event.type, label(event.target), label(event.relatedObject), label(stage.focus));
        }


        /* EN: Name one known focus endpoint or an empty selection.
         * RU: Назвать известного получателя фокуса либо пустой выбор. */
        private function label(value:Object):String
        {
            return value === candidate ? "candidate" : value === alternate ? "alternate" : "none";
        }
    }
}
