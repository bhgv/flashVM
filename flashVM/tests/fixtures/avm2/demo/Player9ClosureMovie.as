// Copyright (c) 2026 bhgv
// EN: Compare static, nested and recursive closure capture with Flex.
// RU: Сверить с Flex захваты статических, вложенных и рекурсивных замыканий.
package demo
{
    import flash.display.MovieClip;

    public class Player9ClosureMovie extends MovieClip
    {
        // EN: Exercise escaped closures and the lexical name of a recursive function.
        // RU: Проверить вышедшие из метода замыкания и лексическое имя рекурсивной функции.
        public function Player9ClosureMovie()
        {
            super();
            var closures:Array = Player9ClosureMovie.makeClosures();
            var readCount:Function = closures[0];
            var addCount:Function = closures[1];
            var addOffset:Function = closures[2];
            trace("sync closures " + readCount() + " " + addCount(5) + " " + addOffset(3) + " " + readCount());
            var recur:String = "owner";
            var factorial:Function = function recur(value:int):int
            {
                if (value < 2)
                {
                    return 1;
                }
                return value * recur(value - 1);
            };
            trace("recursive closure " + factorial(5) + " " + recur);
        }


        // EN: Return two sibling closures and a nested one sharing the same count.
        // RU: Вернуть два соседних и одно вложенное замыкание с общим счётчиком count.
        private static function makeClosures():Array
        {
            var count:int = 1;
            var read:Function = function():int
            {
                return count;
            };
            var add:Function = function(step:int):int
            {
                count += step;
                return count;
            };
            var factory:Function = function(offset:int):Function
            {
                return function(step:int):int
                {
                    count += offset + step;
                    return count;
                };
            };
            count = 10;
            var offsetAdd:Function = factory(2);
            return [read, add, offsetAdd];
        }
    }
}
