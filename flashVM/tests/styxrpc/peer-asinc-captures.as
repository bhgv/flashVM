// Copyright (c) 2026 bhgv
// EN: Transfer captures across actual frames and check a queued publication.
// RU: Передать захваты между настоящими кадрами и проверить публикацию из очереди.
function onEnterFrame() {
    if (!captureStarted) {
        captureStarted = true;
        shared = 40;
        eventSum = 0;
        gate = 0;
        background = 0;
        blockValue = 0;
        primary = [10];
        mirror = primary;
        neverCalled = 0;
        shared.onChangeVarAsinc(function(previous, current, name, writer, version) {
            if (writer) {
                if (version) {
                    eventSum = eventSum + previous + current;
                }
            }
        });
        var factory = function(local) {
            return asinc function(delta) {
                while (!gate) {
                    var waiting = Async.wait();
                }
                local = local + delta;
                shared = shared + 2;
                primary[0] = primary[0] + 2;
                return local + mirror[0] - 12;
            };
        };
        var detached = factory(20);
        var uncalled = asinc function() {
            neverCalled = 1;
        };
        captureTask = detached(2);
        asinc {
            background = background + 1;
        }
        captureBlock = asinc {
            blockValue = blockValue + 3;
            return blockValue;
        };
        warmup = 0;
    }
    warmup = warmup + 1;
    if (!(warmup - 3)) {
        gate = 1;
    }
    var named = captureTask.poll();
    var block = captureBlock.poll();
    if (named.done) {
        if (block.done) {
            if (!(named.status + block.status)) {
                if (!(named.value - 22)) {
                    if (!(block.value - 3)) {
                        if (!(shared - 42)) {
                            if (!(background - 1)) {
                                if (!(eventSum - 82)) {
                                    if (!neverCalled) {
                                        if (!(primary[0] + mirror[0] - 24)) {
                                            primary[0] = 13;
                                            if (!(mirror[0] - 13)) {
                                                captureReported = _root.reportPeerResult();
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
