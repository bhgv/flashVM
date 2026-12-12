// Copyright (c) 2026 bhgv
// EN: Declare the owner scheduler and worker launch for external compiler linkage.
// RU: Объявить очередь владельца и запуск потока для внешнего связывания компилятором.
package flashvm
{
    public final class Async
    {
        // EN: Schedule callback with args. The native runtime supplies the implementation.
        // RU: Запланировать callback с args. Реализацию предоставляет нативный runtime.
        public static native function post(callback:Function, ...args):Number;

        // EN: Launch entry with a snapshot of its scope and args.
        // RU: Запустить entry со снимком его области и аргументов args.
        public static native function run(entry:Function, ...args):Task;
    }
}
