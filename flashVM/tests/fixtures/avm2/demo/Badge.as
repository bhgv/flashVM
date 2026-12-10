// Copyright (c) 2026 bhgv
// EN: Give each linked clip its own values and an instance method.
// RU: Задать каждому связанному клипу собственные значения и метод экземпляра.
package demo {
    import flash.display.MovieClip;

    public final class Badge extends MovieClip {
        private var secret:int = 3; // Only the class's private namespace reaches this field.
        public var counter:int = 4; // Each timeline placement starts at this value.
        public var descendant:*;    // Retains the inner clip after it leaves the timeline.

        // EN: Report the authored transform and frame count, then write an instance slot.
        // RU: Вывести авторское преобразование и число кадров, затем записать слот экземпляра.
        public function Badge() {
            super();
            descendant = getChildByName("inner");
            trace("badge", x, totalFrames, counter, secret);
            ++counter;
        }

        // EN: Add a typed amount to the current counter and return the sum with the private field.
        // RU: Прибавить типизированный аргумент к счётчику и вернуть сумму с закрытым полем.
        public function increment(amount:int):int {
            counter += amount;
            return counter + secret;
        }
    }
}
