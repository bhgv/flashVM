// Copyright (c) 2026 bhgv
// EN: Allocate the declared payload independently from the native elements.
// RU: Выделить объявленное поле отдельно от нативных элементов.
package demo
{
    public dynamic class ArrayBaseList extends Array
    {
        private var info:Object = {text: "field"};


        public function ArrayBaseList(first:String, second:String)
        {
            super(first, second);
        }


        public function message():String
        {
            return info.text;
        }
    }
}
