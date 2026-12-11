/* Copyright (c) 2026 bhgv
 * EN: Extend the readable interface with an independently writable accessor.
 * RU: Расширить интерфейс чтения независимым аксессором записи.
 */
package demo {
    public interface IMeter extends IValue, ICalibration {
        // EN: Read the current measurement. RU: Прочитать текущее измерение.
        function get measurement():int;
        // EN: Store a new measurement. RU: Записать новое измерение.
        function set measurement(value:int):void;
    }
}
