// Copyright (c) 2026 bhgv
// EN: Declare the owner-thread scheduler for external compiler linkage.
// RU: Объявить планировщик владельца для внешнего связывания компилятором.
package flashvm
{
    public final class Async
    {
        // EN: Schedule callback with args. The native runtime supplies the implementation.
        // RU: Запланировать callback с args. Реализацию предоставляет нативный runtime.
        public static native function post(callback:Function, ...args):Number;
    }
}
