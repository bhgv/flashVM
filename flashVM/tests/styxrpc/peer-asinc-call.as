// Copyright (c) 2026 bhgv
// EN: Call the same function inline and in a task whose result is discarded.
// RU: Вызвать одну функцию синхронно и в отдельном потоке без сохранения результата.
// EN: Wait for the caller's write only on the detached invocation.
// RU: Ждать записи от вызывающего только при запуске в отдельном потоке.
function foo(waitForCaller, input) {
    if (waitForCaller) {
        while (!permission) {
            var waiting = Async.wait();
        }
        prefixReply = input + permission;
    }
    return input + 1;
}

// EN: Record the argument's side effect before the caller resumes.
// RU: Отметить вычисление аргумента до продолжения вызывающего.
function nextInput() {
    inputReads = inputReads + 1;
    return 40;
}

var inputReads = 0;
var permission = 0;
var prefixReply = 0;
foo(false, 3);
var prefixInline = foo(false, 41);
asinc foo(true, nextInput());
var readsAtLaunch = inputReads;
permission = 2;

_root.onEnterFrame = function() {
    if (prefixReply) {
        if (!(prefixInline - 42) * !(prefixReply - 42) * !(readsAtLaunch - 1)) {
            var reported = _root.reportPeerResult();
        }
    }
};
