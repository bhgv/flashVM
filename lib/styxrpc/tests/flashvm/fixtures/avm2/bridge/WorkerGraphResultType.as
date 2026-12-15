// Copyright (c) 2026 bhgv
// EN: Observe lazy initialization when restoring a class nested in a worker result.
// RU: Проверить ленивую инициализацию класса внутри результата рабочего потока.
package bridge
{
    public final class WorkerGraphResultType
    {
        public static const observedPending:Boolean = StaticCellMovie.pendingDuringRestore();
    }
}
