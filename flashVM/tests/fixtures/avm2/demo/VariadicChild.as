/* Copyright (c) 2026 bhgv
 * EN: Derived class calling a variadic constructor.
 * RU: Производный класс, вызывающий вариативный конструктор.
 */
package demo {
    public class VariadicChild extends VariadicBase {
        // EN: Pass three fixed arguments to a variadic superclass.
        // RU: Передать три аргумента в вариативный конструктор предка.
        public function VariadicChild(a:int, b:int, c:int) {
            super(a, b, c);
        }
    }
}
