/* Copyright (c) 2026 bhgv
 * EN: Base class that retains the variadic constructor arguments.
 * RU: Базовый класс, сохраняющий аргументы rest конструктора.
 */
package demo {
    public class VariadicBase {
        public var items:Array;

        // EN: Retain the constructor's surplus elements.
        // RU: Сохранить лишние аргументы конструктора.
        public function VariadicBase(first:int, ...tail) {
            items = tail;
        }
    }
}
