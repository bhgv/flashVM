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
            var system:* = System;
            var available:Boolean = "pauseForGCIfCollectionImminent" in system;
            if (system.hasOwnProperty("pauseForGCIfCollectionImminent") != available ||
                system.propertyIsEnumerable("pauseForGCIfCollectionImminent"))
            {
                trace("reflection error");
                return;
            }
            if (!available)
            {
                trace("hidden");
                return;
            }
            var retained:Object = new Object();
            var values:Array = ["stay", retained, "alive"];
            retained.value = 42;
            system.pauseForGCIfCollectionImminent();
            system.pauseForGCIfCollectionImminent(1.5);
            system.pauseForGCIfCollectionImminent(-1);
            system.pauseForGCIfCollectionImminent(Number.NaN);
            var hint:Function = system["pauseForGCIfCollectionImminent"];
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
