// Copyright (c) 2026 bhgv
// EN: Extend an authored class that is present only in another SWF.
// RU: Наследовать авторский класс, определённый только в другом SWF.
package demo
{
    public class LoaderCrossDerived extends LoaderBytesChild implements LoaderPeerContract
    {
        public var localValue:int;

        public function LoaderCrossDerived(value:int)
        {
            super(4);
            localValue = value;
        }

        public override function offset(delta:int):int
        {
            return super.offset(delta) + localValue;
        }

        public override function get quantity():int
        {
            return super.quantity + localValue;
        }

        public override function self():LoaderBytesChild
        {
            return super.self();
        }

        // EN: Override an imported signature from the same root definition and preserve identity.
        // RU: Переопределить сигнатуру из того же корневого фильма и сохранить идентичность.
        public override function retainSignature(value:LoaderSignatureValue):LoaderSignatureValue
        {
            value.marker += 5;
            return super.retainSignature(value);
        }

        // EN: Read the value through the interface declared in the main movie.
        // RU: Прочитать значение через интерфейс, объявленный в основном фильме.
        public function get contractValue():int
        {
            return localValue;
        }

        // EN: Write through the imported setter while preserving the original instance.
        // RU: Выполнить запись через импортированный сеттер с сохранением экземпляра.
        public function set contractValue(value:int):void
        {
            localValue = value;
        }

        // EN: Distinguish the derived protected method from its base implementation.
        // RU: Отличить производный защищённый метод от базовой реализации.
        protected override function dispatchProtected(delta:int):int
        {
            return super.dispatchProtected(delta) + 17;
        }

        // EN: Read the protected getter in the preceding SWF.
        // RU: Вызвать защищённый геттер в предыдущем SWF.
        protected override function get protectedStatus():int
        {
            return super.protectedStatus + this.protectedTotal + 8;
        }

        // EN: Pass the assigned value through the protected setter in the preceding SWF.
        // RU: Передать присваиваемое значение защищённому сеттеру в предыдущем SWF.
        protected override function set protectedStatus(value:int):void
        {
            super.protectedStatus = value + 4;
        }
    }
}
