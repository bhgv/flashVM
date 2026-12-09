// Copyright (c) 2026 bhgv
// EN: Access a package variable that Flex can place in a separate script or ABC.
// RU: Обратиться к переменной пакета, которую Flex может вынести в другой скрипт или ABC.
package demo {
    import flash.display.MovieClip;

    public class DomainMain extends MovieClip {
        // EN: Initialize the display root and report a read followed by a write across scripts.
        // RU: Инициализировать корень сцены и вывести результат чтения и записи между скриптами.
        public function DomainMain() {
            super();
            counter += 1;
            trace("domain value", counter);
        }
    }
}
