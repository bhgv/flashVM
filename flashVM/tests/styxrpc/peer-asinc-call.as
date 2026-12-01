// Copyright (c) 2026 bhgv
// EN: Call the same function inline and in a task whose result is discarded.
// RU: Вызвать одну функцию синхронно и в отдельном потоке без сохранения результата.
function onEnterFrame() {
    if (!prefixStarted) {
        prefixStarted = true;
        prefixReply = 0;
        var permission = 0;
        function foo(waitForCaller, input) {
            if (waitForCaller) {
                while (!permission) {
                    var waiting = Async.wait();
                }
                prefixReply = input + permission;
            }
            return input + 1;
        }
        foo(false, 3);
        prefixInline = foo(false, 41);
        asinc foo(true, 40);
        permission = 2;
    }
    if (prefixReply) {
        if (!(prefixInline - 42) * !(prefixReply - 42)) {
            var reported = _root.reportPeerResult();
        }
    }
}
