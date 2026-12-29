/* Copyright (c) 2026 bhgv
 * EN: One AS3 button with a pluggable host Function.
 * RU: Одна кнопка AS3 со сменным обработчиком хоста.
 */
package
{
    import flash.display.Sprite; /* Draw the button / Рисуем кнопку. */
    import flash.events.MouseEvent; /* Mouse or mapped touch / Мышь или касание. */
    import flash.external.ExternalInterface; /* In-process bridge / Мост хоста. */

    public class LeaseButtonMovie extends Sprite /* The actual display object / Объект отображения. */
    {
        private var handler:Function; /* [GC:] Retained by AS3 / Корень в поле AS3. */
        private var last:int; /* Last successful result / Последний результат. */

        /* EN: Build a clickable rectangle and expose three approved entry points.
         * RU: Создать нажимаемый прямоугольник и три разрешаемых хостом входа. */
        public function LeaseButtonMovie()
        {
            super(); /* Initialize Sprite / Инициализировать Sprite. */
            this.paint(0x606060); /* Gray until a handler is supplied / Серый без обработчика. */
            this.addEventListener("click", this.clicked); /* Subscribe to clicks / Подписка на клик. */
            ExternalInterface.addCallback("setHandler", this.setHandler); /* Host injects or clears / Назначить или снять. */
            ExternalInterface.addCallback("press", this.press); /* Optional automated activation / Автотест. */
            ExternalInterface.addCallback("lastResult", this.lastResult); /* Test-visible result / Проверить ответ. */
        } /* End constructor / Конец конструктора. */


        /* EN: Change the button's appearance without changing hit coordinates.
         * RU: Изменить внешний вид, не меняя координаты области нажатия. */
        private function paint(color:uint):void
        {
            this.graphics.clear(); /* Replace old face / Заменить старую грань. */
            this.graphics.beginFill(color); /* Select current state color / Цвет состояния. */
            this.graphics.drawRect(10, 10, 190, 48); /* Stage coordinates / Координаты сцены. */
            this.graphics.endFill(); /* Complete the hit region / Закончить область. */
        } /* End painting / Конец рисования. */


        /* EN: Replace the Function, using null to disable the button.
         * RU: Заменить Function; null отключает кнопку. */
        public function setHandler(action:Function):void
        {
            this.handler = action; /* No knowledge of local/remote origin / Источник не важен. */
            if (action == null) /* Intentional disconnect / Явное отключение. */
            {
                this.paint(0x606060); /* Gray / Серый. */
            }
            else /* A callable Function / Вызываемая функция. */
            {
                this.paint(0x235887); /* Blue / Синий. */
            } /* Visual readiness / Индикация готовности. */
        } /* End setter / Конец setter. */


        /* EN: Invoke the current handler with one integer; return its result.
         * RU: Вызвать текущий обработчик с одним целым; вернуть результат. */
        public function press():int
        {
            var invokeHandler:Function = this.handler; /* Snapshot the Function / Снимок ссылки. */
            if (invokeHandler != null) /* No call when deliberately disconnected / Не вызывать после отключения. */
            {
                this.last = int(invokeHandler(41)); /* Same API for both providers / Единый вызов. */
                this.paint(0x287a52); /* Green after successful return / Зелёный после ответа. */
            } /* No host invocation while disconnected / Без вызова хоста. */
            return this.last; /* Keep prior successful value / Сохранить результат. */
        } /* End press / Конец press. */


        /* EN: Route a real click through the very same press method.
         * RU: Направить реальное нажатие через тот же press. */
        private function clicked(event:MouseEvent):void
        {
            this.press(); /* Bound handler executes / Вызвать обработчик. */
        } /* End event handler / Конец обработчика. */


        /* EN: Report the last successful number to the host.
         * RU: Вернуть хосту последнее успешное число. */
        public function lastResult():int
        {
            return this.last; /* No network or native call / Без сетевого вызова. */
        } /* End query / Конец запроса. */
    } /* End class / Конец класса. */
} /* End package / Конец пакета. */
