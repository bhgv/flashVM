// Copyright (c) 2026 bhgv
// EN: Export a package function from the first SWF in a shared domain.
// RU: Экспортировать функцию пакета из первого SWF в общем домене.
package demo
{
    // EN: Return a deterministic number to distinguish this export from the peer's function.
    // RU: Вернуть фиксированное вычисление, отличающее экспорт от функции соседнего SWF.
    public function priorExport(value:int):int
    {
        return value * 7 + priorCount - 5;
    }
}
