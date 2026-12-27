// Copyright (c) 2026 bhgv
// EN: Script-created gesture payloads, inheritance and scene dispatch.
// RU: События жестов скрипта, наследование и доставка по сцене.
package
{
    import flash.display.MovieClip; // EN: Scene node. RU: Узел сцены.
    import flash.events.Event; // EN: Base type. RU: Базовый тип.
    import flash.events.GestureEvent; // EN: Shared fields. RU: Общие поля.
    import flash.events.GesturePhase; // EN: Progress constants. RU: Константы фаз.
    import flash.events.PressAndTapGestureEvent; // EN: Two positions. RU: Две точки.
    import flash.events.TransformGestureEvent; // EN: Scale/offset/angle. RU: Масштаб, сдвиг, угол.
    import flash.utils.getDefinitionByName; // EN: Resolve exact class. RU: Найти точный класс.


    // EN: Run the native event checks on the document's single frame.
    // RU: Проверить нативные события в единственном кадре документа.
    public final class GestureMovie extends MovieClip
    {
        // EN: Construct the attached movie and run the test; no external resources.
        // RU: Создать прикреплённый фильм и выполнить тест; внешних ресурсов нет.
        public function GestureMovie()
        {
            super(); // EN: Initialize MovieClip. RU: Инициализировать MovieClip.
            stop();  // EN: No replay required. RU: Повтор кадра не нужен.

            // EN: Print exact phase and event type spellings for profile checks.
            // RU: Вывести точные имена фаз и типов событий для проверки профиля.

            trace("phase", GesturePhase.ALL, GesturePhase.BEGIN,
                GesturePhase.UPDATE, GesturePhase.END);
            trace("constants", GestureEvent.GESTURE_TWO_FINGER_TAP,
                TransformGestureEvent.GESTURE_PAN, TransformGestureEvent.GESTURE_ROTATE,
                TransformGestureEvent.GESTURE_SWIPE, TransformGestureEvent.GESTURE_ZOOM,
                PressAndTapGestureEvent.GESTURE_PRESS_AND_TAP);
            // EN: Omitted parameters must use their public constructor defaults.
            // RU: Пропущенные параметры должны получить значения конструктора.
            var base:GestureEvent = new GestureEvent(GestureEvent.GESTURE_TWO_FINGER_TAP);
            trace("default", base.bubbles, base.cancelable, base.phase === null,
                base.localX, base.localY, base.ctrlKey);
            var emptyTransform:TransformGestureEvent = new TransformGestureEvent(TransformGestureEvent.GESTURE_ZOOM);
            trace("scale defaults", emptyTransform.scaleX, emptyTransform.scaleY, emptyTransform.rotation,
                emptyTransform.offsetX, emptyTransform.offsetY, base.clone() is GestureEvent);
            // EN: This explicit payload has independent scale, rotation and offset.
            // RU: Здесь явно заданы независимые масштаб, угол и смещение.
            var transform:TransformGestureEvent = new TransformGestureEvent(
                TransformGestureEvent.GESTURE_PAN, true, true, GesturePhase.UPDATE,
                12, 20, 2, 3, 45, 4, -5, true, false, true);
            trace("transform", transform is GestureEvent, transform is Event,
                transform.scaleX, transform.scaleY, transform.rotation,
                transform.offsetX, transform.offsetY, transform.ctrlKey, transform.shiftKey);

            // EN: Copies retain payload but not the original dispatch target.
            // RU: Копии сохраняют данные, но не прежнюю цель доставки.
            var copy:TransformGestureEvent = transform.clone() as TransformGestureEvent;
            copy.phase = GesturePhase.END;
            copy.offsetX = 7;
            trace("clone", copy.phase, copy.offsetX, transform.phase, transform.offsetX,
                copy.target === null);
            // EN: The portable diagnostic must identify the concrete class.
            // RU: Переносимая строка диагностики должна назвать конкретный класс.
            trace("string", transform.toString().indexOf("TransformGestureEvent") >= 0);
            // EN: The second point initially uses local coordinates without a target.
            // RU: Вторая точка до доставки использует локальные координаты без цели.
            var tap:PressAndTapGestureEvent = new PressAndTapGestureEvent(
                PressAndTapGestureEvent.GESTURE_PRESS_AND_TAP, true, false,
                GesturePhase.ALL, 6, 8, 24, 30);
            trace("tap", tap is GestureEvent, tap.tapLocalX, tap.tapLocalY,
                tap.tapStageX, tap.tapStageY);
            trace("tapclone", tap.clone() is PressAndTapGestureEvent);
            // EN: Translate a child so the handler can distinguish local/stage points.
            // RU: Сместить дочерний узел, чтобы различать локальные точки и сцены.
            var child:MovieClip = new MovieClip();
            child.x = 100;
            child.y = 40;
            addChild(child);
            // EN: Listener on the parent proves the shared bubbling route.
            // RU: Обработчик родителя проверяет общий путь всплытия.
            addEventListener(PressAndTapGestureEvent.GESTURE_PRESS_AND_TAP, onTap);
            child.dispatchEvent(tap);
            // EN: Dynamic resolution must return the same native class tokens.
            // RU: Динамический поиск должен вернуть те же нативные маркеры классов.
            trace("lookup", getDefinitionByName("flash.events::GesturePhase") === GesturePhase,
                getDefinitionByName("flash.events::TransformGestureEvent") === TransformGestureEvent,
                getDefinitionByName("flash.events::PressAndTapGestureEvent") === PressAndTapGestureEvent);
        }


        // EN: Receive the borrowed event synchronously; no retained external data.
        // RU: Синхронно получить заимствованное событие; внешние данные не удерживаются.
        private function onTap(event:PressAndTapGestureEvent):void
        {
            trace("bubble", event.stageX, event.stageY, event.tapStageX,
                event.tapStageY, event.target !== event.currentTarget);
            event.updateAfterEvent(); // EN: Request redraw. RU: Запрос перерисовки.
        }
    }
}
