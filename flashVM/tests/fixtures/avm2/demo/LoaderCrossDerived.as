// Copyright (c) 2026 bhgv
// EN: Extend an authored class that is present only in another SWF.
// RU: Наследовать авторский класс, определённый только в другом SWF.
package demo
{
    public class LoaderCrossDerived extends LoaderBytesChild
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
    }
}
