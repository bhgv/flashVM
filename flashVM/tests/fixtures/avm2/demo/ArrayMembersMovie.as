// Copyright (c) 2026 bhgv
// EN: Exercise AVM2 Array search and callbacks from ordinary Flex source.
// RU: Проверить поиск и обработчики Array AVM2 из обычного исходника Flex.
package demo
{
    import flash.display.MovieClip;

    public class ArrayMembersMovie extends MovieClip
    {
        private var hits:int = 0; // Times the bound method received an item. / Число вызовов связанного метода.

        // EN: Check both namespaces, mutation, result arrays and exception propagation.
        // RU: Проверить оба пространства имён, изменения, результаты и передачу исключений.
        public function ArrayMembersMovie()
        {
            var data:Array = [7, "7", 7, NaN];
            var empty:Array = [];
            trace("search", data.indexOf(7), data.indexOf("7"), data.lastIndexOf(7),
                data.indexOf(7, -2), data.lastIndexOf(7, -20), data.indexOf(NaN), empty.lastIndexOf(7));

            var sparse:Array = new Array(4);
            sparse[1] = 5;
            sparse[3] = 9;
            var visited:String = "";
            // EN: Delete and add entries during traversal to test live reads and the captured bound.
            // RU: Удалять и добавлять элементы для проверки текущих значений и исходной длины.
            sparse.forEach(function(value:*, index:uint, owner:Array):void
            {
                visited += index + "=" + value + ";";
                if (index == 0)
                {
                    owner[2] = 6;
                    owner.push(11);
                }
                if (index == 1)
                {
                    delete owner[3];
                }
            });
            trace("visit", visited, sparse.length, sparse.indexOf(undefined), sparse.lastIndexOf(undefined));

            var receiver:Object = {factor: 3};
            // EN: Transform each item through an unbound closure with its own receiver.
            // RU: Преобразовать элементы через замыкание с явно переданным получателем.
            var scale:Function = function(value:*, index:uint, owner:Object):*
            {
                return value === undefined ? "hole" : this.factor * value;
            };
            // EN: Accept only odd numeric items. / RU: Выбирать только нечётные числа.
            var odd:Function = function(value:*, index:uint, owner:Array):Boolean
            {
                return value is Number && value % 2 == 1;
            };
            var mapped:Array = sparse.map(scale, receiver);
            var filtered:Array = sparse.filter(odd);
            trace("results", mapped.length, mapped.join(","), filtered.join(","));
            var source:Array = [{size: 4}];
            // EN: Remove the element while selecting it. / RU: Удалить элемент при его выборе.
            var retained:Array = source.filter(function(value:Object, index:uint, owner:Array):Boolean
            {
                owner[index] = null;
                return true;
            });
            trace("retained", retained[0].size, source[0]);

            var stops:int = 0;
            // EN: Return Boolean true on the second call. / RU: Вернуть true при втором вызове.
            var stop:Function = function(value:*, index:uint, owner:Array):*
            {
                ++stops;
                return index == 0 ? 1 : true;
            };
            var first:Boolean = sparse.every(stop);
            var second:Boolean = sparse.some(stop);
            var bound:Boolean = sparse.every(positiveLength);
            trace("predicates", first, second, stops, bound, hits,
                empty.every(null), empty.some(null), sparse.map(null).length);

            var late:* = sparse;
            var mapper:Function = sparse.map;
            var prototypeMap:Function = late["map"];
            var arrayLike:Object = {length: 2};
            arrayLike[0] = 4;
            trace("bound", mapper.length, mapper.apply([2], [scale, receiver]).join(","),
                late["lastIndexOf"](6), "map" in late);
            trace("prototype", prototypeMap.call([2, 4], scale, receiver).join(","),
                prototypeMap.apply(arrayLike, [scale, receiver]).join(","),
                prototypeMap.apply(null, [scale, receiver]).length);

            var dynamicArray:* = [];
            // EN: Shadow the public name on this receiver. / RU: Переопределить публичное имя у получателя.
            dynamicArray["map"] = function():String
            {
                return "own";
            };
            trace("override", dynamicArray.map());

            try
            {
                sparse.filter(positiveLength, receiver);
            }
            catch (boundError:TypeError)
            {
                trace("bound receiver", boundError is TypeError);
            }
            try
            {
                late.filter(4);
            }
            catch (typeError:TypeError)
            {
                trace("callback type", typeError is TypeError);
            }
            try
            {
                late.some();
            }
            catch (arityError:ArgumentError)
            {
                trace("arity", arityError is ArgumentError);
            }
            try
            {
                // EN: Throw from inside a callback. / RU: Бросить исключение внутри обработчика.
                data.map(function(value:*, index:uint, owner:Array):*
                {
                    throw new ArgumentError("callback");
                });
            }
            catch (callbackError:ArgumentError)
            {
                trace("caught", callbackError.message);
            }
        }

        // EN: Verify that the callback's owner and its bound receiver are both intact.
        // RU: Проверить сохранение массива owner и связанного получателя.
        private function positiveLength(value:*, index:uint, owner:Array):Boolean
        {
            ++hits;
            return owner.length > index;
        }
    }
}
