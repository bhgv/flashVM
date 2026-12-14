// Copyright (c) 2026 bhgv
// EN: Check runtime keys against public, private and custom namespace candidates.
// RU: Проверить динамические ключи в открытом, закрытом и пользовательских пространствах.
package demo {
    import flash.display.MovieClip;

    public class ComputedNamespaceMovie extends MovieClip {

        // EN: Exercise the same late name on typed and untyped peers.
        // RU: Проверить одно вычисляемое имя на типизированном и нетипизированном объекте.
        public function ComputedNamespaceMovie() {
            new Subject().test(new Subject(), new Subject(), "cell", "functionCell", "open", "clash");
        }
    }
}

import flash.utils.Dictionary;

namespace firstSpace = "urn:first";   // EN/RU: First custom scope / первое пространство.
namespace secondSpace = "urn:second"; // EN/RU: Second custom scope / второе пространство.

class Parent {
    firstSpace var inherited:int = 21; // EN/RU: Base trait for a late super read / трейт базы для super.


    // EN: Initialize the base class's declared storage.
    // RU: Инициализировать объявленные поля базового класса.
    public function Parent() {
    }


    // EN: Add n to the base slot on the actual receiver.
    // RU: Прибавить n к слоту базы на переданном экземпляре.
    firstSpace function baseValue(n:int):int {
        return firstSpace::inherited + n;
    }
}

dynamic class Subject extends Parent {
    use namespace firstSpace;
    use namespace secondSpace;

    firstSpace var cell:int = 5;            // EN/RU: Writable namespaced slot / записываемый слот в пространстве.
    secondSpace var extra:int = 6;          // EN/RU: Slot from the second space / слот второго пространства.
    private var secret:int = 8;             // EN/RU: Lexically private slot / закрытый слот класса.
    firstSpace var clash:int = 12;          // EN/RU: First conflicting trait / первый конфликтующий трейт.
    secondSpace var clash:int = 13;         // EN/RU: Second conflicting trait / второй конфликтующий трейт.
    secondSpace var inherited:int = 22;     // EN/RU: Closer declaration / ближайшее объявление.
    static firstSpace var staticCell:int = 4; // EN/RU: Class object slot / слот объекта класса.
    firstSpace var factory:Class = Parent;   // EN/RU: Class held in a fixed slot / класс в фиксированном слоте.


    // EN: Initialize the receiver and its base.
    // RU: Инициализировать экземпляр и его базу.
    public function Subject() {
        super();
    }


    // EN: Return the current slot plus n to distinguish a call on this receiver.
    // RU: Вернуть содержимое слота плюс n, подтверждая вызов на этом экземпляре.
    firstSpace function functionCell(n:int):int {
        return cell + n;
    }


    // EN: Supply a getter with no writable side.
    // RU: Предоставить геттер без сеттера.
    firstSpace function get constantCell():int {
        return 61;
    }


    // EN: Trace the n received by a setter with no readable side.
    // RU: Вывести значение n, переданное сеттеру без геттера.
    firstSpace function set writeOnly(n:int):void {
        trace("setter", n);
    }


    // EN: Provide the read side of one of two same-level declarations.
    // RU: Предоставить геттер одного из двух объявлений на одном уровне.
    firstSpace function get competing():int {
        return 63;
    }


    // EN: Identify a write that incorrectly selects a setter before checking ambiguity.
    // RU: Опознать запись, которая выбрала сеттер до проверки неоднозначности.
    secondSpace function set competing(n:int):void {
        trace("unexpected setter", n);
    }


    // EN: Pass peer and other as typed and untyped receivers of key. Use method
    // for a late call, dynamicName for public fallback and ambiguous for two traits.
    // RU: Прочитать key у типизированного peer и нетипизированного other.
    // Вызвать method, проверить открытый dynamicName и два трейта для ambiguous.
    public function test(peer:Subject, other:*, key:String, method:String, dynamicName:String, ambiguous:String):void {
        trace(this[key], peer[key], other[key], this["secret"], this["extra"]);
        this[key] = 9;
        trace(this[key], this[method](2), delete this[key]);

        this[dynamicName] = 14;
        trace(this[dynamicName], delete this[dynamicName], this[dynamicName]);

        var base:String = "inherited";
        var type:Class = Subject;
        var name:String = "staticCell";
        trace(this[base], other.inherited, super[base], type[name]);
        type[name] = 77;
        trace(type[name]);
        super[base] = 29;
        var baseMethod:String = "baseValue";
        trace(super[base], this[base], super[baseMethod](4));
        var constructorName:String = "factory";
        trace(new this[constructorName]() is Parent);

        var qualified:QName = new QName(new Namespace("urn:second"), ambiguous);
        trace(this[qualified]);
        with (this) {
            trace(firstSpace::[key]);
        }

        checkAccess(ambiguous, other);
        checkDictionary(qualified);
    }


    // EN: Check missing accessor sides and a conflict via key and a literal on other.
    // RU: Проверить отсутствующие стороны свойств и конфликт для key и имени у other.
    private function checkAccess(key:String, other:*):void {
        try {
            this["constantCell"] = 2;
        } catch (e:ReferenceError) {
            trace("readonly", e.errorID);
        }
        try {
            trace(this["writeOnly"]);
        } catch (e:ReferenceError) {
            trace("writeonly", e.errorID);
        }
        this["writeOnly"] = 62;
        try {
            trace(this[key]);
        } catch (e:TypeError) {
            trace("ambiguous", e.errorID);
        }
        try {
            trace(other.clash);
        } catch (e:TypeError) {
            trace("static ambiguity", e.errorID);
        }
        try {
            trace(other.competing);
        } catch (e:TypeError) {
            trace("getter ambiguity", e.errorID);
        }
        try {
            other["competing"] = 64;
        } catch (e:TypeError) {
            trace("setter ambiguity", e.errorID);
        }
    }


    // EN: Retain the supplied QName key by identity and delete only that entry.
    // RU: Сохранить переданный ключ QName по идентичности и удалить только эту запись.
    private function checkDictionary(key:QName):void {
        var dictionary:Dictionary = new Dictionary();
        var copy:QName = new QName(key.uri, key.localName);
        dictionary[key] = 81;
        trace(dictionary[key], dictionary[copy], delete dictionary[key], dictionary[key]);
    }
}
