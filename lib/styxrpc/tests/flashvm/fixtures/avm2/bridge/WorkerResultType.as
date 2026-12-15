// Copyright (c) 2026 bhgv
// EN: Observe lazy initialization when a worker returns an authored Class token.
// RU: Проверить ленивый инициализатор при получении авторского Class из потока.
package bridge
{
    public final class WorkerResultType
    {
        public static const observedPending:Boolean = StaticCellMovie.pendingDuringRestore();
    }
}
