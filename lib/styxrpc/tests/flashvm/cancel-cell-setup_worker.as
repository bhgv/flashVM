// Copyright (c) 2026 bhgv
// EN: Interrupt each phase of a named shared cell before exercising the same identity again.
// RU: Прервать каждую фазу общей ячейки и затем снова обратиться к той же ячейке.


// EN: Borrow stage. Attach a cell, then read or replace a value at the selected phase.
// Return 42 from recovery after observing the cancelled assignment's accepted value.
// RU: Принять stage. Присоединить ячейку и выполнить операцию этапа.
// При восстановлении вернуть принятое значение отменённого присваивания 42.
asinc function setupOperation(stage) {
    var answer = 0;
    var port = os.chan("/cell-" + stage, 0);
    var binding = [];
    binding.alias = port.recv();
    if (!(stage - 1)) {
        answer = binding.alias + 0;
    }
    if (!(stage - 2)) {
        answer = binding.alias + 0;
    }
    if (!(stage - 3)) {
        binding.alias = 99;
    }
    if (!(stage - 4)) {
        binding.alias = 42;
    }
    if (!(stage - 5)) {
        answer = binding.alias + 0;
        binding.alias = 73;
    }
    var released = port.delete();
    return answer;
}
