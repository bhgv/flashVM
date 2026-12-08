// Copyright (c) 2026 bhgv
// EN: Keep two separate asinc activations alive for the debugger.
// RU: Удержать две отдельные активации asinc для отладчика.

asinc function spinner(label) {
    var workerLabel = label;
    var count = 0;
    var values = [];
    values.label = label;
    while (true) {
        count = count + 1;
    }
    return workerLabel;
}

debugWorkerA = spinner("worker-a");
debugWorkerB = spinner("worker-b");
trace("asinc target ready");
_root.stop();
