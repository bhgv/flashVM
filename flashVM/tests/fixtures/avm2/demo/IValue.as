/* Copyright (c) 2026 bhgv
 * EN: Read a measurement and apply a typed operation through an interface.
 * RU: Прочитать измерение и вызвать типизированную операцию через интерфейс.
 */
package demo {
    public interface IValue {
        // EN: Add a typed offset to the reading. RU: Прибавить типизированное смещение.
        function offset(delta:int):int;
    }
}
