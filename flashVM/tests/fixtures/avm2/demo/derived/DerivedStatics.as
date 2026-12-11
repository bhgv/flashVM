// Copyright (c) 2026 bhgv
// EN: Resolve a base's public and protected static members in a derived method.
// RU: Разрешить открытые и защищённые статические члены базы в производном методе.
package demo.derived
{
    import demo.StaticState;

    public class DerivedStatics extends StaticState
    {
        public static var shared:int = 80;             // Own slot on the derived class.


        // EN: Use names from the captured scopes of the two class objects.
        // RU: Использовать имена из захваченных областей двух объектов классов.
        public static function raise():int
        {
            return advance(increment) + shared;
        }
    }
}
