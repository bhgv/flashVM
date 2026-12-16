// Copyright (c) 2026 bhgv
// EN: Keep a declared wildcard slot next to a dynamic slot in the worker fixture.
// RU: Хранить объявленный слот типа * рядом с динамическим слотом в проверке задачи.
package demo
{
    public dynamic class WorkerCellOwner
    {
        public var typed:uint; // EN: Coerced shared slot. / RU: Общий слот с приведением типа.
        public var shared:*; // Declared property shared by Ref with a worker.
    }
}
