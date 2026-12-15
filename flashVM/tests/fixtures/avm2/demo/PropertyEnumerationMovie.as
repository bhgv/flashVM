// Copyright (c) 2026 bhgv
// EN: Compare Object property flags on ordinary, authored and indexed storage.
// RU: Сравнить признаки свойств Object в обычном, авторском и индексном хранилищах.
package demo
{
    import flash.display.MovieClip;

    public class PropertyEnumerationMovie extends MovieClip
    {
        // EN: Exercise direct calls, borrowed methods and the Object and Array prototypes.
        // RU: Проверить прямые вызовы, заимствованные методы и прототипы Object и Array.
        public function PropertyEnumerationMovie()
        {
            trace("arity", Object.prototype.setPropertyIsEnumerable.length, Array.prototype.setPropertyIsEnumerable.length);
            var plain:* = {shown:1, hidden:2};
            describe(plain, "plain", "hidden");
            var user:* = new EnumerationOwner();
            user.extra = 5;
            describe(user, "dynamic", "extra");
            describe(user, "declared", "member");
            user.setPropertyIsEnumerable("extra", false);
            delete user.extra;
            user.extra = 8;
            trace("recreated", user.propertyIsEnumerable("extra"));

            var array:* = [4, 5];
            array.note = 7;
            describe(array, "array name", "note");
            describe(array, "array index", "1");
            var authored:* = new EnumerationArray();
            authored.note = 3;
            describe(authored, "authored name", "note");
            describe(authored, "authored index", "0");
            var sealed:* = new EnumerationFixedArray();
            describe(sealed, "sealed index", "1");
            trace("sealed keys", keys(sealed));

            try
            {
                plain.setPropertyIsEnumerable("shown");
            }
            catch (error:ArgumentError)
            {
                trace("missing argument", error.errorID);
            }
            computed(plain, "shown");
            computed(user, "extra");
            computed(array, "note");
            computed(authored, "note");
        }


        // EN: Invoke and borrow public reflection methods through keys assembled at runtime.
        // RU: Вызвать и заимствовать открытые методы рефлексии по вычисляемым ключам.
        private function computed(owner:*, name:String):void
        {
            var methods:Array = ["hasOwnProperty", "setPropertyIsEnumerable", "propertyIsEnumerable"];
            var borrowed:Function = owner[methods[1]];
            borrowed.call(owner, name, false);
            trace("computed", name, owner[methods[0]](name), owner[methods[2]](name), keys(owner));
            owner[methods[1]](name, true);
            trace("restored", name, owner[methods[2]](name));
        }


        // EN: Change the enumeration flag without changing the owner or the value.
        // RU: Изменить признак перечисления, сохраняя владельца и значение.
        private function describe(owner:*, label:String, name:String):void
        {
            trace(label, owner.hasOwnProperty(name), owner.propertyIsEnumerable(name));
            var setFlag:Function = owner.setPropertyIsEnumerable;
            try
            {
                setFlag.call(owner, name, false);
                trace("hidden", owner.hasOwnProperty(name), owner.propertyIsEnumerable(name), keys(owner));
                owner.setPropertyIsEnumerable(name, true);
                trace("shown", owner.propertyIsEnumerable(name), keys(owner));
            }
            catch (error:ReferenceError)
            {
                trace("sealed", error.errorID);
            }
        }


        // EN: Bracket sorted keys so the trace also records an empty enumeration.
        // RU: Ограничить отсортированные ключи скобками, чтобы видеть пустой список.
        private function keys(owner:*):String
        {
            var names:Array = [];
            for (var name:String in owner)
            {
                names.push(name);
            }
            return "[" + names.sort().join(",") + "]";
        }
    }
}

dynamic class EnumerationOwner
{
    public var member:int = 8; // Fixed field of an otherwise dynamic instance.


    // EN: Keep the fixed initializer independent of added names.
    // RU: Инициализировать фиксированное поле отдельно от добавляемых имён.
    public function EnumerationOwner()
    {
    }
}

dynamic class EnumerationArray extends Array
{
    // EN: Make both indexed and named enumeration applicable to the subclass.
    // RU: Создать индексные элементы подкласса для проверки обоих видов имён.
    public function EnumerationArray()
    {
        super(4, 5);
    }
}

class EnumerationFixedArray extends Array
{
    // EN: Keep native indexed values behind a sealed public layout.
    // RU: Сохранить нативные элементы за закрытой схемой открытых свойств.
    public function EnumerationFixedArray()
    {
        super(4, 5);
    }
}
