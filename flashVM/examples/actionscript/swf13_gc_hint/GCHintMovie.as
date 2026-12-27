/* Copyright (c) 2026 bhgv
 * EN: Suggest an owner GC pause at a calm application boundary.
 * RU: Предложить сборку владельцу в спокойной точке приложения.
 */
package
{
    import flash.display.Sprite;
    import flash.system.System;

    public final class GCHintMovie extends Sprite
    {


        // EN: Check admission, default/coerced values and rooted locals across the call.
        // RU: Проверить допуск, умолчания, преобразования и корни локальных значений.
        public function GCHintMovie()
        {
            var available:Boolean = "pauseForGCIfCollectionImminent" in System;
            if (System.hasOwnProperty("pauseForGCIfCollectionImminent") != available ||
                System.propertyIsEnumerable("pauseForGCIfCollectionImminent"))
            {
                trace("reflection error");
                return;
            }
            if (!available)
            {
                trace("hidden");
                return;
            }
            var values:Array = ["stay", new Object(), "alive"];
            values[1].value = 42;
            System.pauseForGCIfCollectionImminent();
            System.pauseForGCIfCollectionImminent(1.5);
            System.pauseForGCIfCollectionImminent(-1);
            System.pauseForGCIfCollectionImminent(NaN);
            var hint:Function = System["pauseForGCIfCollectionImminent"];
            try
            {
                hint(0.5, 0.5);
            }
            catch (e:ArgumentError)
            {
                trace("arity");
            }
            hint(0);
            trace(values[0] + " " + values[1].value + " " + values[2]);
        }
    }
}
