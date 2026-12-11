// Copyright (c) 2026 bhgv
// EN: Supply typed class state, static accessors and a method value.
// RU: Предоставить типизированное состояние класса, аксессоры и значение метода.
package demo
{
    public class StaticState
    {
        private static var amount:int = seed();        // Initial value from another static method.
        public static const limit:int = amount + 8;    // Nonliteral constant initialized by cinit.
        protected static var increment:int = 3;        // Visible to a derived class's methods.
        public static var saved:Function = advance;    // Bound method stored by the initializer.
        public static var marker:StaticState = new StaticState(); // Self construction during cinit.
        public static var shared:int = 10;             // Shares a name with an instance field.
        public var shared:int = 20;                    // Shadows the class member in instance scope.


        // EN: Count lazy initialization through an observable trace.
        // RU: Отметить ленивую инициализацию сообщением trace.
        private static function seed():int
        {
            trace("static seed");
            return 3;
        }


        // EN: Add a typed delta with an optional argument and return the new value.
        // RU: Прибавить типизированное смещение с необязательным аргументом.
        public static function advance(delta:int = 1):int
        {
            amount += delta;
            return amount;
        }


        // EN: Read the class slot through the getter.
        // RU: Прочитать слот класса через геттер.
        public static function get current():int
        {
            return amount;
        }


        // EN: Write the class slot through the setter.
        // RU: Записать слот класса через сеттер.
        public static function set current(next:int):void
        {
            amount = next;
        }


        // EN: Resolve an instance field before the static member with the same name.
        // RU: Разрешить поле экземпляра перед одноимённым статическим членом.
        public function own():int
        {
            return shared + amount;
        }
    }
}
