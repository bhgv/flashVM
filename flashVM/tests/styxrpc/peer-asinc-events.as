// Copyright (c) 2026 bhgv
// EN: Exercise owner completion callbacks while another worker is parked.
// RU: Проверить колбэки владельца, пока другой поток ждёт публикации.

// EN: Observe a replaced callback, a late registration and a cancelled wait.
// RU: Проверить замену колбэка, позднюю подписку и отмену ожидания.
function onTerminalEvent() {
    if (!started) {
        started = true;
        gate = 0;
        beginWait = 0;
        parked = 0;
        unexpected = 0;
        completed = 0;
        late = 0;
        cancelled = 0;
        requested = false;
        subscribedLate = false;

        waitingTask = asinc {
            while (!beginWait) {
                var published = Async.wait();
            }
            parked = 1;
            while (!gate) {
                var ready = Async.wait();
            }
            return 100;
        };
        var first = waitingTask.onDone(function(reply) {
            if (reply.done) {
                cancelled = reply.status;
            }
        });

        completedTask = asinc {
            return 42;
        };
        var replaced = completedTask.onDone(function(reply) {
            unexpected = unexpected + 1;
        });
        var observeDone = completedTask.onDone;
        var second = observeDone(function(reply) {
            if (reply.done * !reply.status * !(reply.value - 42)) {
                completed = completed + 1;
            }
        });
    }
    if (completed * !subscribedLate) {
        subscribedLate = true;
        var third = completedTask.onDone(function(reply) {
            if (reply.done * !reply.status * !(reply.value - 42)) {
                late = late + 1;
            }
        });
    }
    if (late * !beginWait) {
        beginWait = 1;
    }
    if (parked * completed * !requested) {
        requested = true;
        var stopped = waitingTask.cancel();
    }
    if (!(completed - 1) * !(late - 1) * !unexpected * !(!cancelled) * !reported) {
        reported = _root.reportPeerResult();
    }
    return 0 - 1;
}
