// Copyright (c) 2026 bhgv
// EN: Declare the completion values populated by the worker runtime.
// RU: Объявить значения завершения, которые заполняет среда рабочего потока.
package flashvm
{
    public final class TaskResult
    {
        public var done:Boolean;
        public var status:int;
        public var value:*;
    }
}
