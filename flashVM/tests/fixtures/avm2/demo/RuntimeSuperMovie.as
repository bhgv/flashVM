// Copyright (c) 2026 bhgv
// EN: Exercise both shapes of runtime QName on authored superclass traits.
// RU: Проверить обе формы динамического QName на трейтах базового класса.
package demo {
    import flash.display.MovieClip;

    public class RuntimeSuperMovie extends MovieClip {

        // EN: Invoke the same source with a Namespace created at run time.
        // RU: Запустить исходник с пространством имён, созданным при исполнении.
        public function RuntimeSuperMovie() {
            new SuperChild().exercise(new Namespace("urn:super"), "item", "read");
        }
    }
}

namespace baseSpace = "urn:super"; // EN/RU: Trait URI / URI трейтов.

class SuperParent {
    protected var saved:String = "base"; // EN/RU: Base accessor storage / данные свойства базы.

    // EN: Construct the base storage used by inherited accessors.
    // RU: Создать хранилище для наследуемых свойств.
    public function SuperParent() {
    }


    // EN: Return the current value written through the base accessor.
    // RU: Вернуть значение, записанное через свойство базы.
    baseSpace function get item():String {
        return saved;
    }


    // EN: Record the base prefix and supplied value in the instance storage.
    // RU: Записать префикс базы и переданное значение в экземпляр.
    baseSpace function set item(value:String):void {
        saved = "base:" + value;
    }


    // EN: Identify a base call whose return value is consumed.
    // RU: Опознать вызов базы, результат которого использует вызывающий код.
    baseSpace function read():String {
        return "base method";
    }


    // EN: Trace the argument passed to a result-discarding base call.
    // RU: Вывести аргумент вызова базы без возвращаемого значения.
    baseSpace function act(value:int):void {
        trace("base action " + value);
    }
}

class SuperChild extends SuperParent {

    // EN: Identify ordinary virtual reads dispatched to the child.
    // RU: Опознать виртуальное чтение через дочерний класс.
    override baseSpace function get item():String {
        return "child";
    }


    // EN: Identify unexpected virtual dispatch of a base write.
    // RU: Опознать ошибочную отправку записи дочернему классу.
    override baseSpace function set item(value:String):void {
        trace("child setter " + value);
    }


    // EN: Identify ordinary virtual calls dispatched to the child.
    // RU: Опознать виртуальный вызов через дочерний класс.
    override baseSpace function read():String {
        return "child method";
    }


    // EN: Identify unexpected virtual dispatch of the void call.
    // RU: Опознать ошибочную отправку вызова без результата дочернему классу.
    override baseSpace function act(value:int):void {
        trace("child action " + value);
    }


    // EN: Read and write the base accessor and call base methods using space,
    // a computed property prop and method key. Check normal virtual dispatch too.
    // RU: Прочитать и записать свойство базы, вызвать методы через space и
    // динамические ключи prop и method. Проверить и обычный виртуальный вызов.
    public function exercise(space:Namespace, prop:String, method:String):void {
        trace(super.space::item);
        super.space::[prop] = "changed";
        trace(super.space::[prop]);
        trace(super.space::[method]());
        super.space::act(9);
        trace(this.space::item + "|" + this.space::read());
    }
}
