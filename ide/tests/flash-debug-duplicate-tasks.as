// Copyright (c) 2026 bhgv
// EN: Launch two distinct functions with identical compiled bodies.
// RU: Запустить две разные функции с одинаковым скомпилированным телом.

asinc function first(label) {
    var workerLabel = label;
    var count = 0;
    while (true) {
        count = count + 1;
    }
    return workerLabel;
}

asinc function second(label) {
    var workerLabel = label;
    var count = 0;
    while (true) {
        count = count + 1;
    }
    return workerLabel;
}

debugWorkerA = second("worker-a");
debugWorkerB = first("worker-b");
trace("asinc target ready");
_root.stop();
