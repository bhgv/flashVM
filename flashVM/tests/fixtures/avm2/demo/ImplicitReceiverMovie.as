/* Copyright (c) 2027 bhgv
 * EN: Check implicit receivers, shadowing and a fresh object on every loop iteration.
 * RU: Проверить неявный this, затенение и новый объект на каждом проходе цикла.
 */
package demo
{
    import flash.display.MovieClip;
    import flash.utils.getTimer;
    import flash.utils.getDefinitionByName;
    import flash.utils.getQualifiedClassName;
    import flash.utils.getQualifiedSuperclassName;

    public class ImplicitReceiverMovie extends MovieClip
    {
        private var value:int;     /* Counter / Счётчик. */
        private var entries:Array; /* Per-iteration arrays / Массивы итераций. */


        /* EN: Exercise forward calls, captured members and native package names.
         * RU: Проверить вызовы до объявления, поля и встроенные функции пакета. */
        public function ImplicitReceiverMovie()
        {
            super();
            value = 2;
            entries = [];
            while (value < 5)
            {
                var item:Array = [value];
                entries.push(item);
                ++value;
            }
            trace(entries[0][0]);
            trace(entries[2][0]);
            trace(combine(7));
            trace(value);
            x = 31;
            trace(this.x);
            trace(getQualifiedClassName(entries));
            trace(getQualifiedSuperclassName(entries));
            trace(getDefinitionByName("Array") === Array);
            trace(getTimer() >= 0);
        }


        /* EN: The parameter hides the field. RU: Параметр скрывает поле. */
        private function combine(value:int):int
        {
            value += 1;
            return this.value + value;
        }
    }
}
