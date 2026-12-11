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
            sortValues();
            sortFields();
        }

        // EN: Verify flags, the comparator's receiver, sparse entries, and failed sorts.
        // RU: Проверить флаги, получателя компаратора, пропуски и ошибки сортировки.
        private function sortValues():void
        {
            var arrayClass:* = Array;
            trace("flags", arrayClass["CASEINSENSITIVE"], arrayClass["DESCENDING"], arrayClass["UNIQUESORT"],
                arrayClass["RETURNINDEXEDARRAY"], arrayClass["NUMERIC"], "NUMERIC" in arrayClass);
            try
            {
                arrayClass["NUMERIC"] = 0;
            }
            catch (readonly:ReferenceError)
            {
                trace("sort flag readonly", arrayClass["NUMERIC"]);
            }

            var letters:Array = ["Я", "б", "а", "А"];
            trace("case sort", letters.sort(Array.CASEINSENSITIVE) === letters, letters.join(","));
            var numbers:Array = [12, 2, -1, "3", NaN];
            var indices:Array = numbers.sort(Array.NUMERIC | Array.RETURNINDEXEDARRAY);
            trace("indices", indices.join(","), numbers.join(","));
            numbers.sort(Array.NUMERIC | Array.DESCENDING);
            trace("numeric sort", numbers.join(","));
            var duplicates:Array = [7, 7, 3];
            trace("unique", duplicates.sort(Array.NUMERIC | Array.UNIQUESORT | Array.RETURNINDEXEDARRAY),
                duplicates.join(","));

            var sparse:Array = new Array(5);
            sparse[0] = 3;
            sparse[2] = undefined;
            sparse[4] = 1;
            trace("sparse indices", sparse.sort(Array.RETURNINDEXEDARRAY).join(","));
            sparse.sort();
            trace("sparse sort", sparse.length, sparse[0], sparse[1], 2 in sparse, 3 in sparse);

            var values:Array = [1, 3, 2];
            var sawReceiver:Boolean = false;
            // EN: Read the sort receiver and return descending numeric order.
            // RU: Прочитать получателя сортировки и задать обратный числовой порядок.
            values.sort(function(a:Number, b:Number):Number
            {
                sawReceiver = this === values;
                return b - a;
            });
            trace("comparator", sawReceiver, values.join(","));
            // EN: Add a tail element during comparison without including it in the sort.
            // RU: Дописать элемент во время сравнения, сохранив исходную границу сортировки.
            var changing:Array = [3, 1, 2];
            changing.sort(function(a:Number, b:Number):Number
            {
                if (changing.length == 3)
                {
                    changing.push(9);
                }
                return a - b;
            });
            trace("sort growth", changing.join(","));
            try
            {
                // EN: Fail before writeback from within the comparator.
                // RU: Прервать сортировку до записи из компаратора.
                values.sort(function(a:Number, b:Number):Number
                {
                    throw new ArgumentError("order");
                });
            }
            catch (err:ArgumentError)
            {
                trace("sort caught", err.message, values.join(","));
            }
            try
            {
                var invalidNumbers:Array = ["invalid", 1];
                invalidNumbers.sort(Array.NUMERIC);
            }
            catch (invalid:TypeError)
            {
                trace("sort type", invalid is TypeError);
            }
        }

        // EN: Exercise typed getters, per-field options and the generic prototype method.
        // RU: Проверить типизированные геттеры, флаги полей и общую функцию прототипа.
        private function sortFields():void
        {
            var a:ArraySortRecord = new ArraySortRecord(12);
            var b:ArraySortRecord = new ArraySortRecord(2);
            var c:ArraySortRecord = new ArraySortRecord(4);
            var records:Array = [a, b, c];
            var byRank:Array = records.sortOn("rank", Array.NUMERIC | Array.RETURNINDEXEDARRAY);
            trace("getters", byRank.join(","), a.reads, b.reads, c.reads, records[0] === a);

            var rows:Array = [{group: "b", rank: 0}, {group: "a", rank: 2}, {group: "a", rank: 10}];
            trace("fields", rows.sortOn(["group", "rank"],
                [Array.RETURNINDEXEDARRAY, Array.NUMERIC | Array.DESCENDING]).join(","));
            rows.sortOn(["group", "rank"], [0, Array.NUMERIC | Array.DESCENDING]);
            trace("fields order", rows[0].rank, rows[1].rank, rows[2].rank);

            var typed:Function = records.sortOn;
            var late:* = records;
            var prototypeSort:Function = late["sort"];
            var data:Object = {length: 2};
            data[0] = 8;
            data[1] = 3;
            prototypeSort.call(data, Array.NUMERIC);
            trace("sort methods", typed.length, prototypeSort.length, data[0], data[1],
                typed.call([], "rank", Array.NUMERIC | Array.RETURNINDEXEDARRAY).join(","));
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
