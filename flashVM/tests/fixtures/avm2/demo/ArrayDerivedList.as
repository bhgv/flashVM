// Copyright (c) 2026 bhgv
// EN: Forward both values through an authored constructor and inherit its methods.
// RU: Передать оба значения через авторский конструктор и унаследовать его методы.
package demo
{
    public dynamic final class ArrayDerivedList extends ArrayBaseList
    {
        public function ArrayDerivedList(first:String, second:String)
        {
            super(first, second);
        }
    }
}
