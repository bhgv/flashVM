/* Copyright (c) 2026 bhgv
 * EN: Observe initialization of a SWF loaded from its bytes.
 * RU: Проверить инициализацию SWF, загруженного из массива байтов.
 */
package demo
{
    import flash.system.ApplicationDomain;

    public dynamic class LoaderBytesChild extends LoaderBytesBase
    {
        public var product:int = priorExport(3); // Retain the package export. / Сохранить экспорт пакета.
        public static var sharedCount:int = 4; /* Mutable class-side slot. */
        public const locked:int = 9; /* Constant instance slot. */
        private var secret:int = 73; /* Visibility check through the public name. */

        // EN: Capture the scope used when the first frame constructs the child.
        // RU: Запомнить область, в которой первый кадр создаёт потомка.
        public function LoaderBytesChild(increase:int = 0)
        {
            product += increase;
            var domain:ApplicationDomain = ApplicationDomain.currentDomain;
            if (domain.hasDefinition("demo.LoaderDomainMovie"))
            {
                trace("constructor domain", domain.getDefinition("demo.LoaderBytesChild") === LoaderBytesChild);
            }
            trace("child");
        }

        // EN: Check that the bound method keeps the exact receiver.
        // RU: Проверить, что связанный метод сохраняет исходного получателя.
        public function self():LoaderBytesChild
        {
            return this;
        }

        // EN: Update the instance slot and return its value.
        // RU: Обновить слот экземпляра и вернуть его значение.
        public function offset(delta:int):int
        {
            product += delta;
            return product;
        }

        // EN: Call a virtual member from within the original base movie.
        // RU: Вызвать виртуальный метод из исходного фильма с базовым классом.
        public function dispatchOffset(delta:int):int
        {
            return this.offset(delta);
        }

        // EN: Expose the value stored by the paired setter.
        // RU: Вернуть значение, сохранённое связанным сеттером.
        public function get quantity():int
        {
            return product;
        }

        // EN: Store a distinguishable value in the authored slot.
        // RU: Сохранить в авторском слоте значение, отмеченное сеттером.
        public function set quantity(value:int):void
        {
            product = value + 1;
        }

        // EN: Compare runtime dispatch with a call to the original declaring class.
        // RU: Сопоставить вызов через диспетчер с вызовом исходного базового класса.
        public override function inheritedValue():int
        {
            return super.inheritedValue() + 1;
        }

        // EN: Update the class-side field, sharing it between callers.
        // RU: Обновить поле класса, общее для вызывающих скриптов.
        public static function offsetShared(delta:int):int
        {
            sharedCount += delta;
            return sharedCount;
        }
    }
}
